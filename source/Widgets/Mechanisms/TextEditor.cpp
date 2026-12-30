#include "TextEditor.hpp"
#include "Surface.hpp"
#include "PlatformBridge.hpp"
#include "DoubleEncodedString.hpp"
#include "Window.hpp"
#include "EnvironmentView.hpp"
#include <algorithm>
#include <utility>


RetroFuturaGUI::TextEditor::~TextEditor()
{
    ReleaseKeyboardFocus();
}

RetroFuturaGUI::TextEditor::TextEditor(Projection* projection, Surface* parentWindow, const TextLines lines, const OverwriteCaret overwriteCaret, TextEditorHooks hooks)
    : _parentWindow(parentWindow), _lines(lines), _overwriteCaret(overwriteCaret), _hooks(std::move(hooks)), _caret(projection), _selectedArea(projection)
{
    _caret.SetSize(Vector2(_caretThickness, 0.0f)); //updateCaretPosition sets caret size by text size
}

RetroFuturaGUI::Text* RetroFuturaGUI::TextEditor::getActiveText() const
{
    return _hooks._GetActiveText();
}

RetroFuturaGUI::TextEditArea RetroFuturaGUI::TextEditor::getTextArea() const
{
    return _hooks._GetTextArea();
}

bool RetroFuturaGUI::TextEditor::isTextReadOnly() const
{
    return _hooks._IsReadOnly();
}

void RetroFuturaGUI::TextEditor::emitChange()
{
    _hooks._OnChange();
}

void RetroFuturaGUI::TextEditor::SetTransitionSettings(const TransitionSettings* settings)
{
    _caret.SetTransitionSettings(settings);
    _selectedArea.SetTransitionSettings(settings);
}

void RetroFuturaGUI::TextEditor::Interact()
{
    editText();
    moveCaret();

    if(_caret.NeverBlinks())
        return;

    updateCaretBlink();
}

void RetroFuturaGUI::TextEditor::BeginEditing()
{
    _editingEnabled = true;
    _showCaret = true;
    _controllerTyping.Reset();
    TakeKeyboardFocus();
}

void RetroFuturaGUI::TextEditor::EndEditing()
{
    _editingEnabled = false;
    _showCaret = false;
    takeLetter();
}

bool RetroFuturaGUI::TextEditor::IsEditing() const
{
    return _editingEnabled;
}

void RetroFuturaGUI::TextEditor::StartMarking(const uSize boundary)
{
    _isMarking = true;
    _selectedPositionFirst = _selectedPositionLast = boundary;
    setCaretFromBoundary(boundary);
    updateSelectedArea();
}

void RetroFuturaGUI::TextEditor::MarkTo(const uSize boundary)
{
    _selectedPositionLast = boundary;
    setCaretFromBoundary(boundary);
    updateSelectedArea();
}

void RetroFuturaGUI::TextEditor::StopMarking()
{
    _isMarking = false;
}

bool RetroFuturaGUI::TextEditor::IsMarking() const
{
    return _isMarking;
}

void RetroFuturaGUI::TextEditor::SelectFromStart(const uSize characterCount)
{
    _isMarking = false;
    _selectedPositionFirst = 0;
    _selectedPositionLast = characterCount;
    _isSelected = 0 < characterCount;
    setCaretFromBoundary(characterCount);
    updateSelectedArea();
    resetCaretBlink();
}

void RetroFuturaGUI::TextEditor::ClearSelection()
{
    _selectedPositionFirst = 0;
    _selectedPositionLast = 0;
    deselect();
}

bool RetroFuturaGUI::TextEditor::WasEnterPressed() const
{
    return _enterPressed;
}

void RetroFuturaGUI::TextEditor::insertLineBreak()
{
    if(TextLines::Single == _lines)
        return;

    Text* text { getActiveText() };

    if(!text)
        return;

    std::u32string left { text->GetTextUTF32().substr(0, _caretPosition) };
    std::u32string right { text->GetTextUTF32().substr(_caretPosition) };
    text->SetTextUTF32(left + U'\n' + right);
    ++_caretPosition;
    deselect();
    updateCaretPosition();
    emitChange();
}

void RetroFuturaGUI::TextEditor::filterPastedText(std::u32string& text) const
{
    if(TextLines::Multiple == _lines)
    {
        std::erase_if(text, [](const char32_t codepoint) { return U'\n' != codepoint && isInvalidCodepoint(codepoint); });
        return;
    }

    std::ranges::replace(text, U'\n', U' ');
    std::erase_if(text, isInvalidCodepoint);
}

void RetroFuturaGUI::TextEditor::TakeKeyboardFocus()
{
    _keyboardFocus = this;

    //A key down when the focus comes was typed for something else, like the key that opened this box; it types once pressed again
    _focusKeySym = PlatformBridge::Input::GetLastKeySym();
    _focusKeyPressCountSeen = PlatformBridge::Input::GetKeyPressCount(_focusKeySym);
    _enterPressCountSeen = getEnterPressCount();
    _insertPressCountSeen = PlatformBridge::Input::GetKeyPressCount(PB_KEY_INSERT);

    //Keys arrive at the window that has the focus, which is the host's while this window sits in a tab, the view's for a box
    //clicked through an EnvironmentView
    _keyboardWindow = EnvironmentView::redirectWindow(_parentWindow);
    const Surface* keyboardWindow { Window::KeyboardWindowOf(_keyboardWindow) };

    if(!keyboardWindow)
        return;

    keyboardWindow->TakeKeyboardInput();
}

void RetroFuturaGUI::TextEditor::ReleaseKeyboardFocus()
{
    if(this != _keyboardFocus)
        return;

    _keyboardFocus = nullptr;
    PlatformBridge::Input::SetActiveDisplay(nullptr);
    PlatformBridge::Input::SetActiveWindow(0);
}

bool RetroFuturaGUI::TextEditor::HasKeyboardFocus() const
{
    if(this != _keyboardFocus)
        return false;

    //The window keys arrive at, which is the host's while this window sits in a tab
    const Surface* keyboardWindow { Window::KeyboardWindowOf(_keyboardWindow) };

    if(!keyboardWindow)
        return false;

    return PlatformBridge::Input::GetActiveWindowID() == keyboardWindow->GetNativeId();
}

void RetroFuturaGUI::TextEditor::resetCaretBlink()
{
    _caretBlinkState = true;
    _millisecondsPassed = std::chrono::high_resolution_clock::now();
}

void RetroFuturaGUI::TextEditor::deselect()
{
    takeLetter();
    _isMarking = false;
    _isSelected = false;
}

void RetroFuturaGUI::TextEditor::PlaceCaretAfterText()
{
    Text* text { getActiveText() };

    if(!text)
        return;

    deselect();
    _caretPosition = text->GetTextUTF32().size();
    _selectedPositionFirst = _caretPosition;
    _selectedPositionLast = _caretPosition;
    updateCaretPosition();
}

uSize RetroFuturaGUI::TextEditor::getMarkedStart() const
{
    return _selectedPositionFirst < _selectedPositionLast ? _selectedPositionFirst : _selectedPositionLast;
}

uSize RetroFuturaGUI::TextEditor::getMarkedEnd() const
{
    return _selectedPositionFirst < _selectedPositionLast ? _selectedPositionLast : _selectedPositionFirst;
}

uSize RetroFuturaGUI::TextEditor::getKeyStrokeCount(const u32 key) const
{
    if(key == _focusKeySym && PlatformBridge::Input::GetKeyPressCount(key) == _focusKeyPressCountSeen)
        return 0; //the key that was down when the focus came

    return PlatformBridge::Input::GetKeyStrokeCount(key);
}

u32 RetroFuturaGUI::TextEditor::getEnterPressCount()
{
    return PlatformBridge::Input::GetKeyPressCount(PB_KEY_RETURN)
        + PlatformBridge::Input::GetKeyPressCount(PB_KEY_KP_ENTER)
        + PlatformBridge::Input::GetKeyPressCount(PB_KEY_ISO_ENTER);
}

const std::string& RetroFuturaGUI::TextEditor::GetCopiedText() const
{
    return _copiedText;
}

const char* RetroFuturaGUI::TextEditor::GetSelection() const
{
    const Text* text { getActiveText() };

    if(!text)
        return nullptr;

    if(!_isSelected)
        return nullptr;

    //The marks count characters and the string is UTF-8, so the bytes before the selection are measured by encoding them
    const uSize byteOffset { DoubleEncodedString::Utf32ToUtf8(text->GetTextUTF32().substr(0, getMarkedStart())).size() };
    return text->GetTextUTF8().c_str() + byteOffset;
}

std::string RetroFuturaGUI::TextEditor::GetSelectedString() const
{
    const Text* text { getActiveText() };

    if(!text)
        return {};

    if(!_isSelected)
        return {};

    const uSize selectionStart { getMarkedStart() };
    return DoubleEncodedString::Utf32ToUtf8(text->GetTextUTF32().substr(selectionStart, getMarkedEnd() - selectionStart));
}

void RetroFuturaGUI::TextEditor::CopySelectedText()
{
    Text* text { getActiveText() };

    if(!_isSelected)
        return;

    if(!text)
        return;

    const uSize
        selectionStart { getMarkedStart() },
        selectionEnd { getMarkedEnd() };
    std::u32string copiedText { text->GetTextUTF32().substr(selectionStart, selectionEnd - selectionStart) };
    _copiedText = DoubleEncodedString::Utf32ToUtf8(copiedText);
    PlatformBridge::Clipboard::CopyToClipboard(PlatformBridge::Clipboard::ClipboardDatatype::Text, copiedText.data(), copiedText.size() * sizeof(char32_t));
    _textCopied = true;
    emitCopy();
}

void RetroFuturaGUI::TextEditor::CutSelectedText()
{
    if(isTextReadOnly())
        return;

    Text* text { getActiveText() };

    if(!_isSelected)
        return;

    if(!text)
        return;

    const uSize
        selectionStart { getMarkedStart() },
        selectionEnd { getMarkedEnd() };
    std::u32string copiedText { text->GetTextUTF32().substr(selectionStart, selectionEnd - selectionStart) };
    _copiedText = DoubleEncodedString::Utf32ToUtf8(copiedText);
    PlatformBridge::Clipboard::CopyToClipboard(PlatformBridge::Clipboard::ClipboardDatatype::Text, copiedText.data(), copiedText.size() * sizeof(char32_t));
    _textCut = true;
    text->SetTextUTF32(text->GetTextUTF32().substr(0, selectionStart) + text->GetTextUTF32().substr(selectionEnd));
    _selectedPositionFirst = 0;
    _selectedPositionLast = 0;
    updateSelectedArea();
    _isSelected = false;
    setCaretFromBoundary(selectionStart);
    emitCopy();
    emitChange();
}

void RetroFuturaGUI::TextEditor::PasteSelectedText()
{
    if(isTextReadOnly())
        return;

    Text* text { getActiveText() };

    if(!text)
        return;

    const uSize
        selectionStart { getMarkedStart() },
        selectionEnd { getMarkedEnd() };
    std::u32string
        pastedText {},
        rightPart {},
        completeText {};
    void* data { nullptr };
    uSize dataSize { 0 };
    PlatformBridge::Clipboard::PasteFromClipboard(PlatformBridge::Clipboard::ClipboardDatatype::Text, data, &dataSize);

    if(0 == dataSize)
        return;

    pastedText = std::u32string(static_cast<char32_t*>(data), dataSize / sizeof(char32_t));
    filterPastedText(pastedText);

    if(pastedText.empty())
    {
        PlatformBridge::Clipboard::ClearClipboardDataBuffer();
        _textPasted = true;
        return;
    }

    if(_isSelected)
    {
        completeText = text->GetTextUTF32().substr(0, selectionStart);
        rightPart = text->GetTextUTF32().substr(selectionEnd);
        completeText += pastedText + rightPart;
        _isSelected = false;
        text->SetTextUTF32(completeText);
        setCaretFromBoundary(selectionStart + pastedText.size());
        _selectedPositionFirst = 0;
        _selectedPositionLast = 0;
        updateSelectedArea();
    }
    else
    {
        completeText = text->GetTextUTF32().substr(0, _caretPosition);
        rightPart = text->GetTextUTF32().substr(_caretPosition);
        completeText += pastedText + rightPart;
        text->SetTextUTF32(completeText);
        setCaretFromBoundary(_caretPosition + pastedText.size());
    }

    PlatformBridge::Clipboard::ClearClipboardDataBuffer();
    _textPasted = true;
    emitPaste();
    emitChange();
}

void RetroFuturaGUI::TextEditor::moveCaret()
{
    if(!getActiveText())
        return;

    if(!HasKeyboardFocus())
        return;

    //One step per stroke, so a held arrow key moves at the system's repeat rate
    const uSize
        leftStrokeCount { getKeyStrokeCount(PB_KEY_LEFT) },
        rightStrokeCount { getKeyStrokeCount(PB_KEY_RIGHT) },
        upStrokeCount { getKeyStrokeCount(PB_KEY_UP) },
        downStrokeCount { getKeyStrokeCount(PB_KEY_DOWN) };

    for(uSize stroke { 0 }; stroke < leftStrokeCount; ++stroke)
        moveCaretLeft();

    for(uSize stroke { 0 }; stroke < rightStrokeCount; ++stroke)
        moveCaretRight();

    for(uSize stroke { 0 }; stroke < upStrokeCount; ++stroke)
        moveCaretUp();

    for(uSize stroke { 0 }; stroke < downStrokeCount; ++stroke)
        moveCaretDown();
}

void RetroFuturaGUI::TextEditor::moveCaretLeft()
{
    Text* text { getActiveText() };

    if(!text)
        return;

    //The way the glyphs are drawn, so right-to-left text is walked as it reads; in columns, to the next column that way
    deselect();
    _caretPosition = text->GetBoundaryBeside(_caretPosition, CaretMove::Left);
    updateCaretPosition();
}

void RetroFuturaGUI::TextEditor::moveCaretRight()
{
    Text* text { getActiveText() };

    if(!text)
        return;

    deselect();
    _caretPosition = text->GetBoundaryBeside(_caretPosition, CaretMove::Right);
    updateCaretPosition();
}

void RetroFuturaGUI::TextEditor::moveCaretUp()
{
    Text* text { getActiveText() };

    if(!text)
        return;

    //A single line has nowhere to go up or down, unless it runs down a column.
    if(TextLines::Single == _lines && TextFlow::Horizontal == text->GetTextFlow())
        return;

    deselect();
    _caretPosition = text->GetBoundaryBeside(_caretPosition, CaretMove::Up);
    updateCaretPosition();
}

void RetroFuturaGUI::TextEditor::moveCaretDown()
{
    Text* text { getActiveText() };

    if(!text)
        return;

    if(TextLines::Single == _lines && TextFlow::Horizontal == text->GetTextFlow())
        return;

    deselect();
    _caretPosition = text->GetBoundaryBeside(_caretPosition, CaretMove::Down);
    updateCaretPosition();
}

void RetroFuturaGUI::TextEditor::setCaretFromBoundary(const uSize boundary)
{
    takeLetter();
    _caretPosition = boundary;
    updateCaretPosition();
}

bool RetroFuturaGUI::TextEditor::checkForTextCopy()
{
    if((PlatformBridge::Input::IsKeyDown(PB_KEY_CONTROL_L) || PlatformBridge::Input::IsKeyDown(PB_KEY_CONTROL_R))
        && (PlatformBridge::Input::GetKeyPressState(PB_KEY_C) == PlatformBridge::KeyPressState::Press))
    {
        if(!_textCopied)
            CopySelectedText();

        return true;
    }

    _textCopied = false;
    return false;
}

bool RetroFuturaGUI::TextEditor::checkForTextCut()
{
    if((PlatformBridge::Input::IsKeyDown(PB_KEY_CONTROL_L) || PlatformBridge::Input::IsKeyDown(PB_KEY_CONTROL_R))
        && (PlatformBridge::Input::GetKeyPressState(PB_KEY_X) == PlatformBridge::KeyPressState::Press))
    {
        if(!_textCut)
            CutSelectedText();

        return true;
    }

    _textCut = false;
    return false;
}

bool RetroFuturaGUI::TextEditor::checkForTextPaste()
{
    if((PlatformBridge::Input::IsKeyDown(PB_KEY_CONTROL_L) || PlatformBridge::Input::IsKeyDown(PB_KEY_CONTROL_R))
        && (PlatformBridge::Input::GetKeyPressState(PB_KEY_V) == PlatformBridge::KeyPressState::Press))
    {
        if(!_textPasted)
            PasteSelectedText();

        return true;
    }

    _textPasted = false;
    return false;
}

bool RetroFuturaGUI::TextEditor::checkForSelectAllText()
{
    Text* text { getActiveText() };

    if((PlatformBridge::Input::IsKeyDown(PB_KEY_CONTROL_L) || PlatformBridge::Input::IsKeyDown(PB_KEY_CONTROL_R))
        && (PlatformBridge::Input::GetKeyPressState(PB_KEY_A) == PlatformBridge::KeyPressState::Press))
    {
        if(text && (!_isSelected || 0 != _selectedPositionFirst || _selectedPositionLast != text->GetGlyphCount()))
        {
            _selectedPositionFirst = 0;
            _selectedPositionLast = text->GetGlyphCount();
            setCaretFromBoundary(_selectedPositionLast); //may scroll the text, which the highlight is laid out on.
            updateSelectedArea();
        }

        return true;
    }

    return false;
}

void RetroFuturaGUI::TextEditor::checkForEnterPress()
{
    const u32 enterPressCount { getEnterPressCount() };

    //Once per press: holding Enter repeats the line break (which comes with the typed text, not the signal!)
    if(enterPressCount == _enterPressCountSeen)
        return;

    _enterPressCountSeen = enterPressCount;
    emitEnterPressed();
    _enterPressed = true;
}

uSize RetroFuturaGUI::TextEditor::getDeletionStart(std::u32string_view text, const uSize caret)
{
    if(0 == caret)
        return 0;

    if(isRegionalIndicator(text[caret - 1]))
    {
        uSize runStart { caret - 1 };

        while(0 < runStart && isRegionalIndicator(text[runStart - 1]))
            --runStart;

        return 0 == (caret - runStart) % 2 ? caret - 2 : caret - 1;
    }

    uSize start { caret };

    while(0 < start)
    {
        while(0 < start && isEmojiComponent(text[start - 1]))
            --start;

        if(0 < start)
            --start;

        if(0 == start || 0x200Du != text[start - 1])
            break;

        --start;
    }

    return start;
}

void RetroFuturaGUI::TextEditor::checkForTextInput()
{
    if(0 != _focusKeySym && PlatformBridge::Input::GetLastKeySym() == _focusKeySym && PlatformBridge::Input::GetKeyPressCount(_focusKeySym) == _focusKeyPressCountSeen)
        return; //the key that was down when the focus came

    const std::u32string keyText { DoubleEncodedString::Utf8ToUtf32(PlatformBridge::Input::GetInputString()) };
    std::u32string characters {};

    //In the order typed, the system's repeats of held keys included: Backspace comes as \b and Enter as \r
    for(const char32_t codepoint : keyText)
    {
        if(U'\b' != codepoint && U'\r' != codepoint)
        {
            if(!isInvalidCodepoint(codepoint))
                characters += codepoint;

            continue;
        }

        insertText(characters);
        characters.clear();

        if(U'\b' == codepoint)
            deleteBackward();
        else
            insertLineBreak();
    }

    insertText(characters);
}

void RetroFuturaGUI::TextEditor::insertText(const std::u32string& characters)
{
    if(characters.empty())
        return;

    Text* text { getActiveText() };

    if(!text)
        return;

    if(_isSelected)
    {
        const uSize
            selectionStart { getMarkedStart() },
            selectionEnd { getMarkedEnd() };
        text->SetTextUTF32(text->GetTextUTF32().substr(0, selectionStart) + characters + text->GetTextUTF32().substr(selectionEnd));
        _selectedPositionFirst = 0;
        _selectedPositionLast = 0;
        _isSelected = false;
        updateSelectedArea();
        setCaretFromBoundary(selectionStart + characters.size());
    }
    else
    {
        std::u32string left { text->GetTextUTF32().substr(0, _caretPosition) };
        std::u32string right { text->GetTextUTF32().substr(_caretPosition) };

        //In insert mode they replace as many characters after the caret, up to the line's end
        if(_isOverwriting)
            right.erase(0, std::min(characters.size(), right.find(U'\n')));

        text->SetTextUTF32(left + characters + right);
        _caretPosition += characters.size();
        deselect();
        updateCaretPosition();
    }

    emitChange();
}

void RetroFuturaGUI::TextEditor::deleteBackward()
{
    Text* text { getActiveText() };

    if(!text)
        return;

    if(0 == text->GetTextUTF32().size())
        return;

    if(0 == text->GetTextUTF32().front())
        return;

    if(_isSelected)
    {
        const uSize
            selectionStart { getMarkedStart() },
            selectionEnd { getMarkedEnd() };
        text->SetTextUTF32(text->GetTextUTF32().substr(0, selectionStart) + text->GetTextUTF32().substr(selectionEnd));
        _selectedPositionFirst = 0;
        _selectedPositionLast = 0;
        _isSelected = false;
        updateSelectedArea();
        setCaretFromBoundary(selectionStart);
        emitChange();
        return;
    }

    if(0 == _caretPosition)
        return;

    //A whole emoji sequence or flag, so it never goes half
    const uSize deletionStart { getDeletionStart(text->GetTextUTF32(), _caretPosition) };
    std::u32string left { text->GetTextUTF32().substr(0, deletionStart) };
    std::u32string right { text->GetTextUTF32().substr(_caretPosition) };

    text->SetTextUTF32(left + right);
    _caretPosition = deletionStart;
    deselect();
    updateCaretPosition();
    emitChange();
}

void RetroFuturaGUI::TextEditor::editText()
{
    Text* text { getActiveText() };

    if(!text)
        return;

    if(!HasKeyboardFocus())
        return;

    const uSize length { text->GetTextUTF32().size() };

    if(_caretPosition > length)
        _caretPosition = length;

    if(_selectedPositionFirst > length)
        _selectedPositionFirst = length;

    if(_selectedPositionLast > length)
        _selectedPositionLast = length;

    /* Copy and select-all stay available on read-only text; only the mutating paths are gated, which is why
       the _editingEnabled check sits below them rather than at the top. */
    if(checkForTextCopy())
        return;

    if(checkForSelectAllText())
        return;

    const bool readOnly { isTextReadOnly() };

    if(!readOnly && checkForTextCut())
        return;

    if(!readOnly && checkForTextPaste())
        return;

    if(!_editingEnabled || readOnly)
        return;

    if(_enterPressed)
    {
        emitEnterRelease();
        _enterPressed = false;
    }

    checkForInsertKey();
    checkForTextInput();
    checkForEnterPress(); //after the text, so a multiline box's slot sees the line break
    typeWithController();
}

void RetroFuturaGUI::TextEditor::typeWithController()
{
    const Surface* keyboardWindow { Window::KeyboardWindowOf(_keyboardWindow) };

    if(!keyboardWindow || !keyboardWindow->IsFocused())
        return;

    const ControllerTypingInput input { _controllerTyping.Read() };

    switch(input._Action)
    {
        case ControllerTypingAction::Space:
            insertText(U" ");
        break;
        case ControllerTypingAction::Delete:
            deleteBackward();
        break;
        case ControllerTypingAction::Enter:
            insertLineBreak();
            emitEnterPressed();
            _enterPressed = true;
        break;
        case ControllerTypingAction::None:
            if(input._IsCapitalStart && isChoosingLetter())
                chooseLetter(input);
        break;
        default:
            chooseLetter(input);
        break;
    }
}

void RetroFuturaGUI::TextEditor::chooseLetter(const ControllerTypingInput& input)
{
    Text* text { getActiveText() };

    if(!text)
        return;

    const bool isChanging { isChoosingLetter() };
    const char32_t letter { _controllerTyping.Choose(input, isChanging, *text) };

    if(0 == letter)
        return;

    takeLetter();

    if(isChanging)
    {
        std::u32string characters { text->GetTextUTF32() };
        characters[_caretPosition - 1] = letter;
        text->SetTextUTF32(characters);
        updateCaretPosition();
        emitChange();
    }
    else
        insertText(std::u32string(1, letter));

    //A slot of the change may have set another text
    const std::u32string& characters { text->GetTextUTF32() };

    if(0 == _caretPosition || characters.size() < _caretPosition || letter != characters[_caretPosition - 1])
        return;

    _isChoosingLetter = true;
    updateLetterArea();
}

bool RetroFuturaGUI::TextEditor::isChoosingLetter() const
{
    const Text* text { getActiveText() };

    if(!text)
        return false;

    return _isChoosingLetter && 0 < _caretPosition && text->GetTextUTF32().size() >= _caretPosition;
}

void RetroFuturaGUI::TextEditor::takeLetter()
{
    _isChoosingLetter = false;
    _letterAreas.clear();
}

void RetroFuturaGUI::TextEditor::updateLetterArea()
{
    _letterAreas.clear();

    if(!isChoosingLetter())
        return;

    _letterAreas = getLineAreas(_caretPosition - 1, _caretPosition);

    //A mark without a width of its own, as Thai vowels above a letter. The letter carrying it shows the choice
    if(_letterAreas.empty() && 1 < _caretPosition)
        _letterAreas = getLineAreas(_caretPosition - 2, _caretPosition);
}

void RetroFuturaGUI::TextEditor::emitEnterPressed()
{
    _onEnterPressedAsync.EmitAsync();
    _onEnterPressed.Emit();
}

void RetroFuturaGUI::TextEditor::emitEnterRelease()
{
    _onEnterReleasedAsync.EmitAsync();
    _onEnterReleased.Emit();
}

void RetroFuturaGUI::TextEditor::emitCopy()
{
    _onCopyAsync.EmitAsync();
    _onCopy.Emit();
}

void RetroFuturaGUI::TextEditor::emitPaste()
{
    _onPasteAsync.EmitAsync();
    _onPaste.Emit();
}

void RetroFuturaGUI::TextEditor::Connect_OnEnterPressed(const typename Signal<>::Slot& slot, const bool async)
{
    if(async)
        _onEnterPressedAsync.Connect(slot);
    else
        _onEnterPressed.Connect(slot);
}

void RetroFuturaGUI::TextEditor::Connect_OnEnterReleased(const typename Signal<>::Slot& slot, const bool async)
{
    if(async)
        _onEnterReleasedAsync.Connect(slot);
    else
        _onEnterReleased.Connect(slot);
}

void RetroFuturaGUI::TextEditor::Connect_OnCopy(const typename Signal<>::Slot& slot, const bool async)
{
    if(async)
        _onCopyAsync.Connect(slot);
    else
        _onCopy.Connect(slot);
}

void RetroFuturaGUI::TextEditor::Connect_OnPaste(const typename Signal<>::Slot& slot, const bool async)
{
    if(async)
        _onPasteAsync.Connect(slot);
    else
        _onPaste.Connect(slot);
}

void RetroFuturaGUI::TextEditor::Disconnect_OnEnterPressed(const typename Signal<>::Slot& slot)
{
    _onEnterPressedAsync.Disconnect(slot);
    _onEnterPressed.Disconnect(slot);
}

void RetroFuturaGUI::TextEditor::Disconnect_OnEnterReleased(const typename Signal<>::Slot& slot)
{
    _onEnterReleasedAsync.Disconnect(slot);
    _onEnterReleased.Disconnect(slot);
}

void RetroFuturaGUI::TextEditor::Disconnect_OnCopy(const typename Signal<>::Slot& slot)
{
    _onCopyAsync.Disconnect(slot);
    _onCopy.Disconnect(slot);
}

void RetroFuturaGUI::TextEditor::Disconnect_OnPaste(const typename Signal<>::Slot& slot)
{
    _onPasteAsync.Disconnect(slot);
    _onPaste.Disconnect(slot);
}

void RetroFuturaGUI::TextEditor::updateCaretBlink()
{
    if(!_showCaret)
    {
        resetCaretBlink();
        return;
    }

    const f64 elapsedMilliseconds { std::chrono::duration<f64, std::milli>(std::chrono::high_resolution_clock::now() - _millisecondsPassed).count() };

    if(elapsedMilliseconds < _caret.GetBlinkTime())
        return;

    _caretBlinkState = !_caretBlinkState;
    _millisecondsPassed = std::chrono::high_resolution_clock::now();
}

void RetroFuturaGUI::TextEditor::updateCaretPosition()
{
    //Only a caret in use pulls the text after it. A text set while nobody edits it shows from its start
    if(_editingEnabled)
        keepCaretLineVisible();

    placeCaret(_editingEnabled);
}

void RetroFuturaGUI::TextEditor::keepCaretLineVisible()
{
    if(TextLines::Multiple != _lines)
        return;

    Text* text { getActiveText() };

    if(!text)
        return;

    const TextEditArea area { getTextArea() };
    const f32
        fullHeight { getCaretHeight() },
        lineScroll { text->GetLineScrollOffset() };
    const Vector3 caretPosition { text->GetBoundaryPosition(_caretPosition, fullHeight) };

    if(TextFlow::Horizontal == text->GetTextFlow())
    {
        const f32
            top { caretPosition._Y + fullHeight * 0.5f },
            bottom { caretPosition._Y - fullHeight * 0.5f };

        if(top > area._Top) //above the box: scroll back toward the first line
            text->SetLineScrollOffset(lineScroll - (top - area._Top));
        else if(bottom < area._Bottom)
            text->SetLineScrollOffset(lineScroll + (area._Bottom - bottom));

        return;
    }

    //In columns the caret lies across its column, as wide as a line. Scrolling on moves the text right when the later
    //columns lie to the left, and left otherwise
    const f32
        halfLine { text->GetLineHeight() * 0.5f },
        left { caretPosition._X - halfLine },
        right { caretPosition._X + halfLine },
        direction { TextFlow::VerticalRightToLeft == text->GetTextFlow() ? 1.0f : -1.0f };

    if(left < area._Left)
        text->SetLineScrollOffset(lineScroll + direction * (area._Left - left));
    else if(right > area._Right)
        text->SetLineScrollOffset(lineScroll - direction * (right - area._Right));
}

void RetroFuturaGUI::TextEditor::placeCaret(const bool scrollToCaret)
{
    Text* text { getActiveText() };

    if(!text)
        return;

    const f32 fullHeight { getCaretHeight() };
    Vector3 caretPosition { text->GetBoundaryPosition(_caretPosition, fullHeight) };

    //In a column the caret lies across it, as wide as the column, between the characters above and below
    if(TextFlow::Horizontal != text->GetTextFlow())
    {
        if(_isOverwriting)
        {
            moveOverwriteCaret(*text, caretPosition, fullHeight);
            resetCaretBlink();
            return;
        }

        const f32
            halfLength { text->GetLineHeight() * 0.5f },
            clippedLeftX { ClampToTextBounds(caretPosition._X - halfLength) },
            clippedRightX { ClampToTextBounds(caretPosition._X + halfLength) },
            clippedWidth { clippedRightX - clippedLeftX };

        _isCaretInView = 0.0f < clippedWidth && clampToTextBoundsY(caretPosition._Y) == caretPosition._Y;
        _caret.MoveTo(Vector3(clippedLeftX + clippedWidth * 0.5f, caretPosition._Y, caretPosition._Z), Vector2(clippedWidth, _caretThickness));
        resetCaretBlink();
        return;
    }

    //Scrolled away by hand, the caret may lie outside the text area along its line, and hides until the text scrolls back
    const f32 halfThickness { _caretThickness * 0.5f };
    const bool isAlongLineInView { scrollToCaret || ClampToTextBounds(caretPosition._X, halfThickness) == caretPosition._X };

    if(scrollToCaret)
        caretPosition._X = keepCaretVisible(caretPosition._X, halfThickness);

    if(_isOverwriting)
    {
        moveOverwriteCaret(*text, caretPosition, fullHeight);
        resetCaretBlink();
        return;
    }

    const f32
        clippedTopY { clampToTextBoundsY(caretPosition._Y + fullHeight * 0.5f) },
        clippedBottomY { clampToTextBoundsY(caretPosition._Y - fullHeight * 0.5f) },
        clippedHeight { clippedTopY - clippedBottomY };

    _isCaretInView = isAlongLineInView && 0.0f < clippedHeight; //false while the caret's line is outside the text area
    caretPosition._Y = clippedBottomY + clippedHeight * 0.5f;
    _caret.MoveTo(caretPosition, Vector2(_caretThickness, clippedHeight));
    resetCaretBlink();
}

void RetroFuturaGUI::TextEditor::updateSelectedArea()
{
    _isSelected = false;
    _selectedLineAreas.clear();

    Text* text { getActiveText() };

    if(!text)
        return;

    const uSize
        left { getMarkedStart() },
        right { getMarkedEnd() };

    if(left == right) //nothing selected
        return;

    _selectedLineAreas = getLineAreas(left, right);
    _isSelected = !_selectedLineAreas.empty();
}

std::vector<RetroFuturaGUI::SelectedArea::LineArea> RetroFuturaGUI::TextEditor::getLineAreas(const uSize first, const uSize last) const
{
    const Text* text { getActiveText() };

    if(!text)
        return {};

    std::vector<SelectedArea::LineArea> lineAreas {};

    //One box per stretch drawn without a break, where the caret sits (it may be clipped shorter): mixed right-to-left and
    //left-to-right text splits a line's selection, and in columns the boxes run down them
    for(const TextSelectionArea& area : text->GetSelectionAreas(first, last, getCaretHeight()))
    {
        const f32
            clippedLeftX { ClampToTextBounds(area._Center._X - area._Size._X * 0.5f) },
            clippedRightX { ClampToTextBounds(area._Center._X + area._Size._X * 0.5f) },
            width { clippedRightX - clippedLeftX },
            clippedTopY { clampToTextBoundsY(area._Center._Y + area._Size._Y * 0.5f) },
            clippedBottomY { clampToTextBoundsY(area._Center._Y - area._Size._Y * 0.5f) },
            height { clippedTopY - clippedBottomY };

        if(0.0f >= width || 0.0f >= height) //skip whatever is outside the visible text area
            continue;

        lineAreas.push_back(SelectedArea::LineArea { ._Center = Vector2(clippedLeftX + width * 0.5f, clippedBottomY + height * 0.5f), ._Size = Vector2(width, height) });
    }

    return lineAreas;
}

void RetroFuturaGUI::TextEditor::DrawSelectedArea()
{
    if(!_letterAreas.empty())
        _selectedArea.Draw(_letterAreas);

    if(!_isSelected)
        return;

    _selectedArea.Draw(_selectedLineAreas);
}

void RetroFuturaGUI::TextEditor::DrawCaret()
{
    if(isCaretBehindText())
        return;

    drawShownCaret();
}

void RetroFuturaGUI::TextEditor::DrawCaretBehindText()
{
    if(!isCaretBehindText())
        return;

    drawShownCaret();
}

bool RetroFuturaGUI::TextEditor::isCaretBehindText() const
{
    return _isOverwriting && OverwriteCaret::Block == _overwriteCaret;
}

void RetroFuturaGUI::TextEditor::drawShownCaret()
{
    if(!_showCaret)
        return;

    if(!_isCaretInView)
        return;

    if(_caret.NeverBlinks() || _caretBlinkState)
        _caret.Draw();
}

f32 RetroFuturaGUI::TextEditor::ClampToTextBounds(const f32 worldX, const f32 halfExtent) const
{
    const TextEditArea area { getTextArea() };
    const f32
        left { area._Left + halfExtent },
        right { area._Right - halfExtent };

    if(left > right) //the requested extent is wider than the text area itself
        return (area._Left + area._Right) * 0.5f;

    if(worldX < left)
        return left;

    if(worldX > right)
        return right;

    return worldX;
}

f32 RetroFuturaGUI::TextEditor::clampToTextBoundsY(const f32 worldY) const
{
    const TextEditArea area { getTextArea() };

    if(worldY < area._Bottom)
        return area._Bottom;

    if(worldY > area._Top)
        return area._Top;

    return worldY;
}

f32 RetroFuturaGUI::TextEditor::keepCaretVisible(const f32 worldX, const f32 halfExtent)
{
    Text* text { getActiveText() };

    if(!text)
        return worldX;

    const TextEditArea area { getTextArea() };
    const f32
        left { area._Left + halfExtent },
        right { area._Right - halfExtent },
        scrollOffset { text->GetScrollOffset() };

    if(left > right) //the requested extent is wider than the text area itself
        return (area._Left + area._Right) * 0.5f;

    if(worldX > right) //scroll the text left so the caret lands exactly on the edge
    {
        text->SetScrollOffset(scrollOffset + worldX - right);
        return right;
    }

    if(worldX < left && 0.0f < scrollOffset) //scroll back right, as far as there's room to
    {
        const f32
            wantedScrollOffset { scrollOffset + worldX - left },
            newScrollOffset { 0.0f < wantedScrollOffset ? wantedScrollOffset : 0.0f };

        text->SetScrollOffset(newScrollOffset);
        return worldX + scrollOffset - newScrollOffset; //shift the caret by as much as the text scrolled
    }

    return ClampToTextBounds(worldX, halfExtent); //nothing left to scroll - fall back to a hard clamp
}

f32 RetroFuturaGUI::TextEditor::getCaretHeight() const
{
    Text* text { getActiveText() };

    if(!text)
        return 0.0f;

    return text->GetGlyphSize() * _caretHeightFactor;
}

RetroFuturaGUI::Caret& RetroFuturaGUI::TextEditor::GetCaret()
{
    return _caret;
}

const RetroFuturaGUI::Caret& RetroFuturaGUI::TextEditor::GetCaret() const
{
    return _caret;
}

RetroFuturaGUI::SelectedArea& RetroFuturaGUI::TextEditor::GetSelectedArea()
{
    return _selectedArea;
}

const RetroFuturaGUI::SelectedArea& RetroFuturaGUI::TextEditor::GetSelectedArea() const
{
    return _selectedArea;
}

bool RetroFuturaGUI::TextEditor::IsOverwriting() const
{
    return _isOverwriting;
}

void RetroFuturaGUI::TextEditor::checkForInsertKey()
{
    //Presses, not the system's repeats, so holding Insert switches once
    const u32 pressCount { PlatformBridge::Input::GetKeyPressCount(PB_KEY_INSERT) };

    if(pressCount == _insertPressCountSeen)
        return;

    const u32 newPressCount { pressCount - _insertPressCountSeen };
    _insertPressCountSeen = pressCount;

    if(0 == newPressCount % 2)
        return;

    _isOverwriting = !_isOverwriting;
    updateCaretPosition();
}

void RetroFuturaGUI::TextEditor::moveOverwriteCaret(Text& text, const Vector3& caretPosition, const f32 fullHeight)
{
    //The character after the caret, as it is drawn: right to left it may lie to the caret's left, in a column below it. Past
    //the line's end, a box about a narrow character long
    const std::u32string& characters { text.GetTextUTF32() };
    const bool
        hasCharacter { _caretPosition < characters.size() && U'\n' != characters[_caretPosition] },
        isColumn { TextFlow::Horizontal != text.GetTextFlow() };
    const f32
        narrowLength { fullHeight * 0.35f },
        halfColumnWidth { text.GetLineHeight() * 0.5f };
    Vector4 box //left, bottom, right, top
    {
        isColumn ? caretPosition._X - halfColumnWidth : caretPosition._X,
        isColumn ? caretPosition._Y - narrowLength : caretPosition._Y - fullHeight * 0.5f,
        isColumn ? caretPosition._X + halfColumnWidth : caretPosition._X + narrowLength,
        isColumn ? caretPosition._Y : caretPosition._Y + fullHeight * 0.5f
    };

    if(hasCharacter)
    {
        const std::vector<TextSelectionArea> areas { text.GetSelectionAreas(_caretPosition, _caretPosition + 1, fullHeight) };

        if(!areas.empty())
        {
            const Vector2
                center { areas.front()._Center },
                halfSize { areas.front()._Size * 0.5f };
            box = Vector4(center - halfSize, center + halfSize);
        }
    }

    const f32
        clippedLeftX { ClampToTextBounds(box._X) },
        clippedRightX { ClampToTextBounds(box._Z) },
        clippedWidth { clippedRightX - clippedLeftX },
        clippedBottomY { clampToTextBoundsY(box._Y) },
        clippedTopY { clampToTextBoundsY(box._W) },
        clippedHeight { clippedTopY - clippedBottomY };

    //A block behind the character: a little further back than the text, which is drawn over it
    if(OverwriteCaret::Block == _overwriteCaret)
    {
        _isCaretInView = 0.0f < clippedWidth && 0.0f < clippedHeight;
        _caret.MoveTo(Vector3(clippedLeftX + clippedWidth * 0.5f, clippedBottomY + clippedHeight * 0.5f, caretPosition._Z - _blockCaretDepthOffset), Vector2(clippedWidth, clippedHeight));
        return;
    }

    //Under the character, as thick as the caret is wide
    const f32
        thickness { _caretThickness * 1.5f },
        bottomY { box._Y + thickness * 0.5f };

    _isCaretInView = 0.0f < clippedWidth && clampToTextBoundsY(bottomY) == bottomY;
    _caret.MoveTo(Vector3(clippedLeftX + clippedWidth * 0.5f, bottomY, caretPosition._Z), Vector2(clippedWidth, thickness));
}

void RetroFuturaGUI::TextEditor::StepCaret(const SelectionDirection direction)
{
    //The caret is after the letter being chosen already
    if(SelectionDirection::Right == direction && isChoosingLetter())
    {
        takeLetter();
        resetCaretBlink();
        return;
    }

    switch(direction)
    {
        case SelectionDirection::Left:
            moveCaretLeft();
        break;
        case SelectionDirection::Right:
            moveCaretRight();
        break;
        case SelectionDirection::Up:
            moveCaretUp();
        break;
        case SelectionDirection::Down:
            moveCaretDown();
        break;
        default:
        break;
    }
}

void RetroFuturaGUI::TextEditor::FollowText()
{
    updateCaretPosition();
    updateLetterArea();

    //Only a selection shown: the marks of one dropped (by an arrow key, say) stay, and would show it again
    if(!_isSelected)
        return;

    updateSelectedArea();
}

void RetroFuturaGUI::TextEditor::FollowScroll()
{
    placeCaret(false);
    updateLetterArea();

    //Only a selection shown. The marks of one dropped (by an arrow key, say) stay, and would show it again
    if(!_isSelected)
        return;

    updateSelectedArea();
}