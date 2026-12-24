#include "ITextBox.hpp"
#include "Surface.hpp"
#include "Window.hpp"
#include "PlatformBridge.hpp"
#include <algorithm>
#include <array>


RetroFuturaGUI::ITextBox::ITextBox(std::string_view name, Projection* projection, IHierarchyNode* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow, const TextLines lines)
   : IWidget(name, projection, parentWidget, parentWidgetTypeID, parentWindow),
     _placeholder(projection),
     _text(projection, [this](const WidgetTextChange change) { textChanged(change); }, &_placeholder),
     _editor
     {
         projection,
         parentWindow,
         lines,
         OverwriteCaret::Block,
         TextEditorHooks
         {
             ._GetActiveText = [this]() { return &_text.GetElement(); },
             ._GetTextArea = [this]() { return getTextArea(); },
             ._IsReadOnly = [this]() { return _readOnly; },
             ._OnChange = [this]() { textEdited(); }
         }
     }
{
    _lines = lines;
    _isSelectableFlag = true;
    _placeholder.SetBuiltInColors(styleKey(), std::array { glm::vec4(0.5f, 0.5f, 0.5f, 1.0f) }, ColorState::Enabled);
    _border.SetBuiltInColors(styleKey(), std::array { glm::vec4(1.0f, 0.35f, 0.35f, 1.0f) }, ColorState::Invalid); //a text that doesn't read as its value's type.
    _text.SetTransitionSettings(&_transitionSettings);
    _placeholder.SetTransitionSettings(&_transitionSettings);
    _editor.SetTransitionSettings(&_transitionSettings);
    _background.SetTransitionSettings(&_transitionSettings);
    _border.SetTransitionSettings(&_transitionSettings);
    useBorderGap(&_background, &_border);
    useFlavors(&_background, &_border, &_text);
    useSubPartFlavors(_placeholder, StylePart::Placeholder);
    useSubPartFlavors(_editor.GetCaret(), StylePart::Caret);
    useSubPartFlavors(_editor.GetSelectedArea(), StylePart::SelectedArea);
}

void RetroFuturaGUI::ITextBox::textChanged(const WidgetTextChange change)
{
    if(WidgetTextChange::String != change)
        return;

    //Text set by code rather than typed. No keystroke placed the caret and its old place may lie past the new text's end
    _editor.PlaceCaretAfterText();
}

void RetroFuturaGUI::ITextBox::Draw()
{
    _background.Draw();
    _border.Draw();
    _editor.DrawSelectedArea();
    _editor.DrawCaretBehindText();

    if(!_text.GetElement().GetTextUTF32().empty())
    {
        _text.Draw();
        _editor.DrawCaret();
        return;
    }

    _placeholder.Draw();

    _editor.DrawCaret();
}

void RetroFuturaGUI::ITextBox::applySize(const Vector3& size)
{
    IWidget::applySize(size);

    _background.SetSize(size.GetXY());
    _border.SetSize(size.GetXY());
    _text.SetSize(glm::vec2(size._X, size._Y));
    _placeholder.SetSize(glm::vec2(size._X, size._Y));
    _editor.FollowText(); //the area they are clipped to changed
}

void RetroFuturaGUI::ITextBox::applyPosition(const Vector3& position)
{
    IWidget::applyPosition(position);

    _background.SetPosition(position);
    _editor.GetSelectedArea().SetPosition(position + glm::vec3(0.0f, 0.0f, 0.1f));
    _border.SetPosition(position + glm::vec3(0.0f, 0.0f, 0.2f));
    _text.SetPosition(position + glm::vec3(0.0f, 0.0f, 0.3f));
    _placeholder.SetPosition(position + glm::vec3(0.0f, 0.0f, 0.3f));
    _editor.GetCaret().SetPosition(position + glm::vec3(0.0f, 0.0f, 0.5f));
    _editor.FollowText(); //after the text, which they are laid out on
}

void RetroFuturaGUI::ITextBox::interact()
{
    const PointerState pointer { readPointer() };
    glm::vec2 mousePos { pointer._Position };
    bool
        isMouseTextBoxPressed { pointer._LeftButtonPressed },
        isMouseInside { pointer._HasPosition && isPointInside(mousePos) };

    if(_editor.IsEditing() && !_mouseEnteredFlag && !_editor.IsMarking() && isMouseTextBoxPressed)
        _editor.EndEditing();

    //Escape ends the edit, as B does on a controller, so the keys can move the selection again
    if(_editor.HasKeyboardFocus() && 0 < PlatformBridge::Input::GetKeyStrokeCount(PB_KEY_ESCAPE))
        stopEditing();

    _editor.Interact();

    if(pointer._IsCaptured)
        return; //ScrollView above has taken the pointer. Typing still works, the keyboard was handled above

    scrollText(pointer, isMouseInside);

    if(_editor.IsMarking())
    {
        if(isMouseTextBoxPressed && pointer._HasPosition)
        {
            requestCursorIcon(PlatformBridge::CursorIcon::Text); //also once the drag leaves the box
            //clamp before the hit-test, so the selection doesn't extend outside the visible text area
            //also consider scrolling when marking goes out of bounds
            _editor.MarkTo(_text.GetElement().GetBoundaryAtPosition(mousePos));
        }
        else
        {
            _editor.StopMarking();
        }
    }

    //Followed before the pointer is checked, so a press carried in from elsewhere is no click here!
    const PressEdges press { followPress(isMouseTextBoxPressed) };

    //Selected by the keys or a controller, it shows as hovered, and their confirm button starts the edit
    const bool hasSelection { isSelected() };
    const SelectionPress selectionPress { readSelectionPress() };

    if(!_isEnabledFlag || (!isMouseInside && !hasSelection)) //no action and mouse leave
    {
        if(press._IsRelease || selectionPress._IsRelease)
            _pressStartedInside = false; //let go elsewhere, so there is no release here

        if(_mouseEnteredFlag)
        {
            _mouseEnteredFlag = false;
            _onMouseLeaveAsync.EmitAsync();
            _onMouseLeave.Emit();
            setColors(getRestingColorState());
        }

        if(!_editor.IsEditing())
            _editor.ReleaseKeyboardFocus();

        return;
    }

    bool isHovering = _isEnabledFlag && (isMouseInside || hasSelection);
    if(isHovering) // hover
    {
        if(isMouseInside)
            requestCursorIcon(PlatformBridge::CursorIcon::Text);

        _whileHoverAsync.EmitAsync();
        _whileHover.Emit();
    }

    if (isHovering && !_mouseLeftFlag && !_mouseEnteredFlag) //enter
    {
        _mouseEnteredFlag = true;
        _onMouseEnterAsync.EmitAsync();
        _onMouseEnter.Emit();
        setColors(ColorState::Hover);
    }

    if (press._IsStart) //click
    {
        _pressStartedInside = true;
        _onClickAsync.EmitAsync();
        _onClick.Emit();
        setColors(ColorState::Clicked);
        _editor.BeginEditing();
        _editor.StartMarking(_text.GetElement().GetBoundaryAtPosition(glm::vec2(_editor.ClampToTextBounds(mousePos.x), mousePos.y)));
    }
    else if(selectionPress._IsStart) //confirm. Starts the edit with the caret after the text, or ends it, as a controller has no Enter
    {
        _pressStartedInside = true;
        _onClickAsync.EmitAsync();
        _onClick.Emit();
        setColors(ColorState::Clicked);

        if(_editor.IsEditing())
            stopEditing();
        else
        {
            _editor.BeginEditing();
            _editor.PlaceCaretAfterText();
        }
    }
    else if((press._IsRelease || selectionPress._IsRelease) && _pressStartedInside) //release
    {
        _pressStartedInside = false;
        _onReleaseAsync.EmitAsync();
        _onRelease.Emit();

        if(isHovering)
            setColors(ColorState::Hover);
        else
            setColors(getRestingColorState());
    }

}

bool RetroFuturaGUI::ITextBox::takeSelectionDirection(const SelectionDirection direction)
{
    //All of them while it is edited, so the selection stays until Back. A controller's step the caret, as the arrow keys do
    if(!_editor.IsEditing())
        return false;

    _editor.StepCaret(direction);
    return true;
}

bool RetroFuturaGUI::ITextBox::takeSelectionBack()
{
    if(!_editor.IsEditing())
        return false;

    stopEditing();
    return true;
}

void RetroFuturaGUI::ITextBox::stopEditing()
{
    _editor.EndEditing();
    _editor.ReleaseKeyboardFocus();
}

void RetroFuturaGUI::ITextBox::scrollText(const PointerState& pointer, const bool isPointerInside)
{
    if(!_isEnabledFlag || !isPointerInside)
        return;

    Text& text { _text.GetElement() };
    const bool isHorizontal { TextFlow::Horizontal == text.GetTextFlow() };

    //Across the lines only a box of several has room to scroll. Along them only a horizontal text, whose lines run sideways
    const f32
        maxLineScroll { TextLines::Multiple == _lines ? text.GetMaxLineScroll() : 0.0f },
        alongOverflow { isHorizontal ? text.GetWidth() - (_size._X - 2.0f * text.GetPadding()) : 0.0f },
        maxAlongScroll { 0.0f < alongOverflow ? alongOverflow : 0.0f };

    if(0.0f >= maxLineScroll && 0.0f >= maxAlongScroll) //all of it shows: the wheel stays for the containers around the box
        return;

    const u32 linesPerNotch { PlatformBridge::Input::GetWheelScrollLines() };
    //0 lines means a page per notch: As far as the box shows
    const f32 notchDistance { 0 == linesPerNotch ? (isHorizontal ? _size._Y : _size._X) : static_cast<f32>(linesPerNotch) * text.GetLineHeight() };
    f32
        lineScroll { text.GetLineScrollOffset() },
        alongScroll { text.GetScrollOffset() };
    WheelParts takenParts { WheelParts::None };

    if(0.0f < maxLineScroll)
    {
        if(0.0f != pointer._Wheel.y) //away from the user scrolls back toward the first line, in rows and columns alike
        {
            lineScroll -= pointer._Wheel.y * notchDistance;
            takenParts = takenParts | WheelParts::Vertical;
        }

        //A finger dragging on a touch screen: The lines follow it. Columns follow it sideways, the later ones coming in from
        //the left when they lie to the left
        if(isHorizontal && 0.0f != pointer._Drag.y)
        {
            lineScroll += pointer._Drag.y; //y runs up, so dragging up shows the lines further down
            takenParts = takenParts | WheelParts::Vertical;
        }
        else if(!isHorizontal && 0.0f != pointer._Drag.x)
        {
            lineScroll += TextFlow::VerticalRightToLeft == text.GetTextFlow() ? pointer._Drag.x : -pointer._Drag.x;
            takenParts = takenParts | WheelParts::Horizontal;
        }
    }

    if(0.0f < maxAlongScroll)
    {
        if(0.0f != pointer._Wheel.x)
        {
            alongScroll += pointer._Wheel.x * notchDistance;
            takenParts = takenParts | WheelParts::Horizontal;
        }

        if(0.0f != pointer._Drag.x)
        {
            alongScroll -= pointer._Drag.x;
            takenParts = takenParts | WheelParts::Horizontal;
        }
    }

    if(WheelParts::None == takenParts)
        return;

    Window::TakeWheel(_parentWindow, takenParts);
    text.SetLineScrollOffset(std::clamp(lineScroll, 0.0f, maxLineScroll));
    //A text overflows its box where its alignment lets it run: past the right edge, past the left one, or half past each
    const f32 alongStart
    {
        TextAlignment::Right == text.GetTextAlignment() ? -maxAlongScroll
            : TextAlignment::Center == text.GetTextAlignment() ? -maxAlongScroll * 0.5f
            : 0.0f
    };
    text.SetScrollOffset(std::clamp(alongScroll, alongStart, alongStart + maxAlongScroll));
    _editor.FollowScroll(); //the caret and selection move with the text, without scrolling it back to the caret
}

void RetroFuturaGUI::ITextBox::TakeKeyboardFocus()
{
    _editor.BeginEditing();
    _editor.SelectFromStart(_text.GetElement().GetGlyphCount());
}

void RetroFuturaGUI::ITextBox::applyColors(const ColorState state)
{
    _background.SetColorState(state);
    _border.SetColorState(state);
    _text.SetColorState(state);
}

RetroFuturaGUI::Background& RetroFuturaGUI::ITextBox::GetBackground()
{
    return _background;
}

const RetroFuturaGUI::Background& RetroFuturaGUI::ITextBox::GetBackground() const
{
    return _background;
}

RetroFuturaGUI::Border& RetroFuturaGUI::ITextBox::GetBorder()
{
    return _border;
}

const RetroFuturaGUI::Border& RetroFuturaGUI::ITextBox::GetBorder() const
{
    return _border;
}

RetroFuturaGUI::TextEditArea RetroFuturaGUI::ITextBox::getTextArea() const
{
    return { ._Left = _position._X - _size._X * 0.5f, ._Bottom = _position._Y - _size._Y * 0.5f, ._Right = _position._X + _size._X * 0.5f, ._Top = _position._Y + _size._Y * 0.5f };
}

RetroFuturaGUI::WidgetText& RetroFuturaGUI::ITextBox::GetText()
{
    return _text;
}

const RetroFuturaGUI::WidgetText& RetroFuturaGUI::ITextBox::GetText() const
{
    return _text;
}

RetroFuturaGUI::WidgetText& RetroFuturaGUI::ITextBox::GetPlaceholder()
{
    return _placeholder;
}

const RetroFuturaGUI::WidgetText& RetroFuturaGUI::ITextBox::GetPlaceholder() const
{
    return _placeholder;
}

void RetroFuturaGUI::ITextBox::EnableReadOnly(const bool enable)
{
    _readOnly = enable;
}

bool RetroFuturaGUI::ITextBox::IsReadOnly() const
{
    return _readOnly;
}

RetroFuturaGUI::Caret& RetroFuturaGUI::ITextBox::GetCaret()
{
    return _editor.GetCaret();
}

const RetroFuturaGUI::Caret& RetroFuturaGUI::ITextBox::GetCaret() const
{
    return _editor.GetCaret();
}

RetroFuturaGUI::SelectedArea& RetroFuturaGUI::ITextBox::GetSelectedArea()
{
    return _editor.GetSelectedArea();
}

const RetroFuturaGUI::SelectedArea& RetroFuturaGUI::ITextBox::GetSelectedArea() const
{
    return _editor.GetSelectedArea();
}

const std::string& RetroFuturaGUI::ITextBox::GetCopiedText() const
{
    return _editor.GetCopiedText();
}

const char* RetroFuturaGUI::ITextBox::GetSelection() const
{
    return _editor.GetSelection();
}

std::string RetroFuturaGUI::ITextBox::GetSelectedString() const
{
    return _editor.GetSelectedString();
}

void RetroFuturaGUI::ITextBox::CopySelectedText()
{
    _editor.CopySelectedText();
}

void RetroFuturaGUI::ITextBox::CutSelectedText()
{
    _editor.CutSelectedText();
}

void RetroFuturaGUI::ITextBox::PasteSelectedText()
{
    _editor.PasteSelectedText();
}

void RetroFuturaGUI::ITextBox::Connect_OnEnterPressed(const typename Signal<>::Slot& slot, const bool async)
{
    _editor.Connect_OnEnterPressed(slot, async);
}

void RetroFuturaGUI::ITextBox::Connect_OnEnterReleased(const typename Signal<>::Slot& slot, const bool async)
{
    _editor.Connect_OnEnterReleased(slot, async);
}

void RetroFuturaGUI::ITextBox::Connect_OnCopy(const typename Signal<>::Slot& slot, const bool async)
{
    _editor.Connect_OnCopy(slot, async);
}

void RetroFuturaGUI::ITextBox::Connect_OnPaste(const typename Signal<>::Slot& slot, const bool async)
{
    _editor.Connect_OnPaste(slot, async);
}

void RetroFuturaGUI::ITextBox::Disconnect_OnEnterPressed(const typename Signal<>::Slot& slot)
{
    _editor.Disconnect_OnEnterPressed(slot);
}

void RetroFuturaGUI::ITextBox::Disconnect_OnEnterReleased(const typename Signal<>::Slot& slot)
{
    _editor.Disconnect_OnEnterReleased(slot);
}

void RetroFuturaGUI::ITextBox::Disconnect_OnCopy(const typename Signal<>::Slot& slot)
{
    _editor.Disconnect_OnCopy(slot);
}

void RetroFuturaGUI::ITextBox::Disconnect_OnPaste(const typename Signal<>::Slot& slot)
{
    _editor.Disconnect_OnPaste(slot);
}

void RetroFuturaGUI::ITextBox::textEdited()
{
    if(_editor.WasEnterPressed())
        return;

    _text.EmitChange();
}

void RetroFuturaGUI::ITextBox::enabledChanged()
{
    if(_isEnabledFlag)
        return;

    _editor.EndEditing();
}
