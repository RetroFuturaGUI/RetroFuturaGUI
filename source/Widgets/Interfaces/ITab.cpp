#include "ITab.hpp"
#include "Surface.hpp"
#include "PlatformBridge.hpp"
#include "Shader.hpp"
#include "Window.hpp"
#include <algorithm>
#include <cmath>
#include <optional>

RetroFuturaGUI::ITab::ITab(std::string_view name, Projection* projection, IHierarchyNode* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow)
    : IWidget(name, projection, parentWidget, parentWidgetTypeID, parentWindow)
{
    _isSelectableFlag = true; //its strip, see getSelectionArea

    //The field elements draw once per field, in its colors, so they switch at once
    _background.SetTransitionSettings(&_transitionSettings);
    _border.SetTransitionSettings(&_transitionSettings);
    useBorderGap(&_background, &_border);
    useFlavors(&_background, &_border, nullptr);
    useSubPartFlavors(_fieldStyle.GetBackground(), StylePart::FieldStyleBackground);
    useSubPartFlavors(_fieldStyle.GetBorder(), StylePart::FieldStyleBorder);
    useSubPartFlavors(_closeButton.GetBackground(), StylePart::CloseButtonBackground);
    useSubPartFlavors(_closeButton.GetIcon(), StylePart::CloseButtonIcon);
    useSubPartFlavors(_scrollButton.GetBackground(), StylePart::ScrollButtonBackground);
    useSubPartFlavors(_scrollButton.GetIcon(), StylePart::ScrollButtonIcon);

    _border.SetBuiltInWidth(styleKey(), 0.0f); //no frame until one is asked for, since a Frame starts with a 5 px border
    _background.SetBuiltInColors(styleKey(), std::array { Vector4(0.055f, 0.055f, 0.075f, 1.0f) }, ColorState::Enabled);
    _background.SetBuiltInColors(styleKey(), std::array { Vector4(0.055f, 0.055f, 0.075f, 1.0f) }, ColorState::Disabled);
    _closeButton.GetBackground().SetBuiltInCornerRadii(styleKey(), Vector4(_closeButtonSize * 0.25f));
    _scrollButton.GetBackground().SetBuiltInCornerRadii(styleKey(), Vector4(_closeButtonSize * 0.25f));
    setFieldStyleDefaults();
}

void RetroFuturaGUI::ITab::applyPosition(const Vector3& position)
{
    IWidget::applyPosition(position);
    _background.SetPosition(position);
    _border.SetPosition(position + Vector3(0.0f, 0.0f, _zStep * 8.0f)); //over the fields
    contentAreaChanged();
}

void RetroFuturaGUI::ITab::applySize(const Vector3& size)
{
    IWidget::applySize(size);
    _background.SetSize(size.GetXY());
    _border.SetSize(size.GetXY());
    contentAreaChanged();
}

void RetroFuturaGUI::ITab::SetStripHeight(const f32 height)
{
    _stripHeight = std::max(height, 0.0f);
    contentAreaChanged(); //the content area changed with it.
}

f32 RetroFuturaGUI::ITab::GetStripHeight() const
{
    return _stripHeight;
}

void RetroFuturaGUI::ITab::SetFieldWidthRange(const f32 minimumWidth, const f32 maximumWidth)
{
    _minimumFieldWidth = std::max(minimumWidth, 1.0f);
    _maximumFieldWidth = std::max(maximumWidth, _minimumFieldWidth);
}

f32 RetroFuturaGUI::ITab::GetMinimumFieldWidth() const
{
    return _minimumFieldWidth;
}

f32 RetroFuturaGUI::ITab::GetMaximumFieldWidth() const
{
    return _maximumFieldWidth;
}

void RetroFuturaGUI::ITab::SetFieldSpacing(const f32 spacing)
{
    _fieldSpacing = std::max(spacing, 0.0f);
}

f32 RetroFuturaGUI::ITab::GetFieldSpacing() const
{
    return _fieldSpacing;
}

void RetroFuturaGUI::ITab::SetTitleFontFamily(std::string_view fontFamily, const f32 fontSize, const FontSizeUnit sizeUnit, const PlatformBridge::Fonts::Slant slant, const PlatformBridge::Fonts::Weight weight)
{
    _titleFontFamily = fontFamily;
    _titleFontSize = FontManager::ToPixels(fontSize, sizeUnit);
    _titleFontSlant = slant;
    _titleFontWeight = weight;

    for(Field& field : _fields)
        applyTitleFont(field._TitleText.get());

    titleFontChanged();
}

const std::string& RetroFuturaGUI::ITab::GetTitleFontFamily() const
{
    return _titleFontFamily;
}

PlatformBridge::Fonts::Slant RetroFuturaGUI::ITab::GetTitleFontSlant() const
{
    return _titleFontSlant;
}

PlatformBridge::Fonts::Weight RetroFuturaGUI::ITab::GetTitleFontWeight() const
{
    return _titleFontWeight;
}

f32 RetroFuturaGUI::ITab::GetTitleFontSize(const FontSizeUnit sizeUnit) const
{
    return FontManager::FromPixels(_titleFontSize, sizeUnit);
}

void RetroFuturaGUI::ITab::SetTitleColors(std::span<const Vector4> colors, const ColorState state)
{
    if(ColorState::Selected == state || ColorState::Invalid == state)
        return; //the selected field's title shows the same colors as the others, and a field is never invalid

    colorOf(_titleColors, state).assign(colors.begin(), colors.end());
}

const std::vector<RetroFuturaGUI::Vector4>& RetroFuturaGUI::ITab::GetTitleColors(const ColorState state) const
{
    return colorFor(_titleColors, state, false);
}

void RetroFuturaGUI::ITab::SetTitlePadding(const f32 padding)
{
    _titlePadding = std::max(padding, 0.0f);
}

f32 RetroFuturaGUI::ITab::GetTitlePadding() const
{
    return _titlePadding;
}

void RetroFuturaGUI::ITab::SetCloseButtonSize(const f32 size)
{
    _closeButtonSize = std::max(size, 0.0f);

    //Rasterized at twice the size the cross draws at, so it stays smooth when it is scaled down
    const i32 resolution { std::max(static_cast<i32>(std::lround(_closeButtonSize * _closeIconScale * 2.0f)), 8) };
    _closeButton.GetIcon().Rasterize(IntVector2(resolution));
    _closeButton.GetBackground().SetBuiltInCornerRadii(styleKey(), Vector4(_closeButtonSize * 0.25f));
    _scrollButton.GetIcon().Rasterize(IntVector2(resolution)); //the arrows are as large as the close buttons.
    _scrollButton.GetBackground().SetBuiltInCornerRadii(styleKey(), Vector4(_closeButtonSize * 0.25f));
}

f32 RetroFuturaGUI::ITab::GetCloseButtonSize() const
{
    return _closeButtonSize;
}

RetroFuturaGUI::IconButton& RetroFuturaGUI::ITab::GetCloseButton()
{
    return _closeButton;
}

const RetroFuturaGUI::IconButton& RetroFuturaGUI::ITab::GetCloseButton() const
{
    return _closeButton;
}

RetroFuturaGUI::IconButton& RetroFuturaGUI::ITab::GetScrollButton()
{
    return _scrollButton;
}

const RetroFuturaGUI::IconButton& RetroFuturaGUI::ITab::GetScrollButton() const
{
    return _scrollButton;
}

RetroFuturaGUI::Box& RetroFuturaGUI::ITab::GetFieldStyle()
{
    return _fieldStyle;
}

const RetroFuturaGUI::Box& RetroFuturaGUI::ITab::GetFieldStyle() const
{
    return _fieldStyle;
}

void RetroFuturaGUI::ITab::SetContentCornerRadii(const Vector4& radii)
{
    _contentCornerRadii = radii;
    contentCornerRadiiChanged();
}

const RetroFuturaGUI::Vector4& RetroFuturaGUI::ITab::GetContentCornerRadii() const
{
    return _contentCornerRadii;
}

RetroFuturaGUI::Background& RetroFuturaGUI::ITab::GetBackground()
{
    return _background;
}

const RetroFuturaGUI::Background& RetroFuturaGUI::ITab::GetBackground() const
{
    return _background;
}

RetroFuturaGUI::Border& RetroFuturaGUI::ITab::GetBorder()
{
    return _border;
}

const RetroFuturaGUI::Border& RetroFuturaGUI::ITab::GetBorder() const
{
    return _border;
}

bool RetroFuturaGUI::ITab::showsCloseButtons() const
{
    return true;
}

bool RetroFuturaGUI::ITab::dragsOutOfStrip([[maybe_unused]] const uSize index, [[maybe_unused]] const Vector2& point)
{
    return false;
}

void RetroFuturaGUI::ITab::fieldsReordered()
{
}

uSize RetroFuturaGUI::ITab::getSlotCount() const
{
    return _fields.size();
}

uSize RetroFuturaGUI::ITab::getFieldSlot(const uSize index) const
{
    return index;
}

void RetroFuturaGUI::ITab::contentAreaChanged()
{
}

void RetroFuturaGUI::ITab::contentCornerRadiiChanged()
{
}

void RetroFuturaGUI::ITab::titleFontChanged()
{
}

uSize RetroFuturaGUI::ITab::insertField(IHierarchyNode* item, std::string_view title, const uSize index)
{
    std::unique_ptr<Text> titleText { std::make_unique<Text>(&_projection) };
    applyTitleFont(titleText.get());
    titleText->SetTextUTF8(title);
    const uSize place { std::min(index, _fields.size()) };
    _fields.insert(std::next(_fields.begin(), static_cast<i64>(place)),
                   Field { ._Item = item, ._Title = std::string(title), ._TitleText = std::move(titleText), ._Shown = {}, ._HasShown = false });
    return place;
}

void RetroFuturaGUI::ITab::selectField(const uSize index, const bool emitSignal)
{
    if(index >= _fields.size())
        return;

    IHierarchyNode* item { _fields[index]._Item };

    if(item == _selectedItem)
        return;

    _selectedItem = item;
    scrollSlotIntoView(index);
    fieldSelected(item, emitSignal);
}

void RetroFuturaGUI::ITab::setFieldTitle(const uSize index, std::string_view title)
{
    if(index >= _fields.size())
        return;

    Field& field { _fields[index] };

    if(field._Title == title)
        return;

    field._Title = title;

    if(!field._TitleText)
        return;

    field._TitleText->SetTextUTF8(title);
}

bool RetroFuturaGUI::ITab::eraseField(const uSize index)
{
    if(index >= _fields.size())
        return false;

    IHierarchyNode* item { _fields[index]._Item };
    _fields.erase(std::next(_fields.begin(), static_cast<i64>(index)));
    _hoveredField = _kNoField;
    _hoveredCloseButton = _kNoField;
    _pressedCloseButton = _kNoField;

    if(_pressedItem == item)
    {
        _pressedItem = nullptr;
        _isDraggingField = false;
    }

    if(_selectedItem != item)
        return false;

    _selectedItem = nullptr;
    return true;
}

void RetroFuturaGUI::ITab::reselectAfterErase(const uSize index)
{
    if(_fields.empty())
    {
        selectionCleared();
        return;
    }

    //The field now in its place takes over, or the one before it when it was the last
    selectField(std::min(index, _fields.size() - 1), true);
}

bool RetroFuturaGUI::ITab::takeSelectionDirection(const SelectionDirection direction)
{
    if(_isCloseButtonSelected)
    {
        _isCloseButtonSelected = false;
        return true;
    }

    if(SelectionDirection::Left != direction && SelectionDirection::Right != direction)
        return false;

    //The field beside the shown one, in the order the strip shows them. Past the first or last the selection moves on
    const uSize shown { indexOf(_selectedItem) };

    if(_kNoField == shown)
        return false;

    const bool isRight { SelectionDirection::Right == direction };
    const uSize slot { getFieldSlot(shown) };

    if(!isRight && 0 == slot)
        return false;

    const uSize targetSlot { isRight ? slot + 1 : slot - 1 };

    for(uSize index { 0 }; index < _fields.size(); ++index)
    {
        if(targetSlot != getFieldSlot(index))
            continue;

        selectField(index, true);
        return true;
    }

    return false;
}

bool RetroFuturaGUI::ITab::takeSelectionBack()
{
    const bool wasOnCloseButton { _isCloseButtonSelected };
    _isCloseButtonSelected = false;
    return wasOnCloseButton;
}

void RetroFuturaGUI::ITab::followSelection()
{
    const uSize shown { indexOf(_selectedItem) };

    if(!isSelected() || !showsCloseButtons() || _kNoField == shown)
    {
        _isCloseButtonSelected = false;
        return;
    }

    if(!readSelectionPress()._IsStart)
        return;

    _isCloseButtonSelected = !_isCloseButtonSelected;

    if(_isCloseButtonSelected)
        return;

    closeField(shown);
}

RetroFuturaGUI::Vector4 RetroFuturaGUI::ITab::getSelectionArea() const
{
    return getStripRect();
}

uSize RetroFuturaGUI::ITab::indexOf(const IHierarchyNode* item) const
{
    if(!item)
        return _kNoField;

    for(uSize index { 0 }; index < _fields.size(); ++index)
    {
        if(_fields[index]._Item == item)
            return index;
    }

    return _kNoField;
}

void RetroFuturaGUI::ITab::followPointer()
{
    followSelection();
    const PointerState pointer { readPointer() };
    const bool
        isPressed { pointer._LeftButtonPressed },
        pressedThisFrame { isPressed && !_wasPressed };
    _wasPressed = isPressed;

    if(!isPressed)
    {
        _pressedItem = nullptr;
        _isDraggingField = false;
        _pressedCloseButton = _kNoField;
        _pressedScrollButton = ScrollSide::None;
    }

    if(pointer._IsCaptured || !pointer._HasPosition)
    {
        _hoveredField = isSelected() ? indexOf(_selectedItem) : _kNoField; //selected by the keys or a controller, the shown field looks hovered
        _hoveredCloseButton = _isCloseButtonSelected ? _hoveredField : _kNoField;
        _hoveredScrollButton = ScrollSide::None;
        return; //a ScrollView above has taken the pointer, or a popup lies over the window
    }

    const Vector2 point { pointer._Position };
    _hoveredField = fieldAt(point);
    _hoveredCloseButton = showsCloseButtons() && _kNoField != _hoveredField && contains(closeButtonRect(fieldRect(_hoveredField)), point) ? _hoveredField : _kNoField;
    _hoveredScrollButton = ScrollSide::None;

    if(hasHiddenFields(false) && contains(scrollButtonRect(false), point))
        _hoveredScrollButton = ScrollSide::Left;
    else if(hasHiddenFields(true) && contains(scrollButtonRect(true), point))
        _hoveredScrollButton = ScrollSide::Right;

    if(!_isEnabledFlag)
        return;

    scrollByWheel(pointer);

    //An arrow scrolls the strip by one field, and held a moment, on until it is let go. It pauses while the pointer is off it
    if(pressedThisFrame && ScrollSide::None != _hoveredScrollButton)
    {
        _pressedScrollButton = _hoveredScrollButton;
        _scrollHoldSeconds = 0.0f;
        _dragScrollClock = StepClock {};
        _dragScrollClock.TakeSeconds(); //starts the clock
        scrollStrip((ScrollSide::Right == _hoveredScrollButton ? 1.0f : -1.0f) * (getFieldWidth() + _fieldSpacing));
        return;
    }

    if(isPressed && ScrollSide::None != _pressedScrollButton)
    {
        const f32 seconds { _dragScrollClock.TakeSeconds() };
        _scrollHoldSeconds += seconds;

        if(_hoveredScrollButton != _pressedScrollButton || _scrollRepeatDelay > _scrollHoldSeconds)
            return;

        scrollStrip((ScrollSide::Right == _pressedScrollButton ? 1.0f : -1.0f) * _dragScrollSpeed * seconds);
        return;
    }

    if(pressedThisFrame)
    {
        //Like a window bar's close button, the cross acts on-press.
        if(_kNoField != _hoveredCloseButton)
        {
            _pressedCloseButton = _hoveredCloseButton;
            closeField(_hoveredCloseButton);
            return;
        }

        if(_kNoField != _hoveredField)
            pressField(_hoveredField, point);

        return;
    }

    if(!isPressed)
        return;

    dragField(point);
}

void RetroFuturaGUI::ITab::pressField(const uSize index, const Vector2& point)
{
    if(index >= _fields.size())
        return;

    IHierarchyNode* item { _fields[index]._Item };

    if(!item)
        return;

    const Vector4 field { slotRect(getFieldSlot(index)) };
    _pressedItem = item;
    _pressPoint = point;
    _grabOffset = Vector2(point._X - field._X, field._Y + field._W - point._Y); //from the top-left corner, y running downward
    _dragLeft = field._X;
    _sidewaysTravel = 0.0f;
    _isDraggingField = false;
    _dragScrollClock = StepClock {};
    selectField(index, true);
}

void RetroFuturaGUI::ITab::dragField(const Vector2& point)
{
    if(!_pressedItem)
        return;

    const uSize index { indexOf(_pressedItem) };

    if(_kNoField == index)
    {
        _pressedItem = nullptr;
        _isDraggingField = false;
        return;
    }

    const Vector2 travel { point - _pressPoint };
    _sidewaysTravel = std::max(_sidewaysTravel, std::abs(travel._X));

    if(!_isDraggingField)
    {
        if(_dragThreshold >= travel.GetLength())
            return;

        _isDraggingField = true;
    }

    if(dragsOutOfStrip(index, point))
        return;

    //Held past an end of the field area, it scrolls the strip along.
    const Vector4 area { getFieldArea() };
    const f32 seconds { _dragScrollClock.TakeSeconds() };

    if(point._X < area._X)
        scrollStrip(-_dragScrollSpeed * seconds);
    else if(point._X > area._X + area._Z)
        scrollStrip(_dragScrollSpeed * seconds);

    //The field follows the cursor along the strip and takes the slot its middle is nearest to
    const Vector4
        first { slotRect(0) },
        last { slotRect(_fields.size() - 1) };
    _dragLeft = std::clamp(point._X - _grabOffset._X, first._X, std::max(first._X, last._X));
    const uSize slot { slotAt(_dragLeft + first._Z * 0.5f) };

    if(slot == index)
        return;

    //The fields in between shift by one toward where it came from
    if(slot < index)
        std::rotate(std::next(_fields.begin(), static_cast<i64>(slot)), std::next(_fields.begin(), static_cast<i64>(index)), std::next(_fields.begin(), static_cast<i64>(index + 1)));
    else
        std::rotate(std::next(_fields.begin(), static_cast<i64>(index)), std::next(_fields.begin(), static_cast<i64>(index + 1)), std::next(_fields.begin(), static_cast<i64>(slot + 1)));

    fieldsReordered();
}

uSize RetroFuturaGUI::ITab::fieldAt(const Vector2& point) const
{
    if(!contains(getFieldArea(), point))
        return _kNoField;

    //The dragged field lies over the others
    const uSize dragged { _isDraggingField ? indexOf(_pressedItem) : _kNoField };

    if(_kNoField != dragged && contains(fieldRect(dragged), point))
        return dragged;

    for(uSize index { 0 }; index < _fields.size(); ++index)
    {
        const Vector4 field { fieldRect(index) };

        if(!isInFieldArea(field))
            continue;

        if(contains(field, point))
            return index;
    }

    return _kNoField;
}

RetroFuturaGUI::ColorState RetroFuturaGUI::ITab::fieldState(const uSize index) const
{
    if(!_isEnabledFlag)
        return ColorState::Disabled;

    if(index < _fields.size() && _pressedItem == _fields[index]._Item)
        return ColorState::Clicked;

    if(index == _hoveredField)
        return ColorState::Hover;

    return ColorState::Enabled;
}

RetroFuturaGUI::Vector4 RetroFuturaGUI::ITab::getStripRect() const
{
    const f32
        height { std::min(std::max(_stripHeight, 0.0f), std::max(_size._Y, 0.0f)) },
        left { _position._X - _size._X * 0.5f },
        top { _position._Y + _size._Y * 0.5f };

    return Vector4(left, top - height, _size._X, height);
}

RetroFuturaGUI::Vector4 RetroFuturaGUI::ITab::getContentRect() const
{
    const Vector4 strip { getStripRect() };
    const f32 bottom { _position._Y - _size._Y * 0.5f };
    return Vector4(strip._X, bottom, strip._Z, std::max(strip._Y - bottom, 0.0f));
}

f32 RetroFuturaGUI::ITab::getFieldWidth() const
{
    const uSize count { getSlotCount() };

    if(0 == count)
        return _maximumFieldWidth;

    const f32 available { getStripRect()._Z - _fieldSpacing * static_cast<f32>(count + 1) };
    return std::clamp(available / static_cast<f32>(count), _minimumFieldWidth, _maximumFieldWidth);
}

RetroFuturaGUI::Vector4 RetroFuturaGUI::ITab::slotRect(const uSize slot) const
{
    const Vector4 area { getFieldArea() };
    const f32 width { getFieldWidth() };

    //The fields stand on the strip's bottom edge, where the content begins, with the spacing above them, and scrolled left
    //by the strip's scroll while they don't fit.
    return Vector4(area._X - _stripScroll + _fieldSpacing + static_cast<f32>(slot) * (width + _fieldSpacing), area._Y, width, std::max(area._W - _fieldSpacing, 0.0f));
}

RetroFuturaGUI::Vector4 RetroFuturaGUI::ITab::fieldRect(const uSize index) const
{
    Vector4 field { slotRect(getFieldSlot(index)) };

    if(index >= _fields.size())
        return field;

    const Vector2 shown { _fields[index]._HasShown ? _fields[index]._Shown.Get() : getFieldTarget(index) };
    field._X = shown._X;
    field._Z = shown._Y;
    return field;
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::ITab::getFieldTarget(const uSize index) const
{
    const Vector4 slot { slotRect(getFieldSlot(index)) };

    if(!_isDraggingField)
        return Vector2(slot._X, slot._Z);

    if(index >= _fields.size())
        return Vector2(slot._X, slot._Z);

    if(_pressedItem != _fields[index]._Item)
        return Vector2(slot._X, slot._Z);

    return Vector2(_dragLeft, slot._Z);
}

void RetroFuturaGUI::ITab::syncFieldRects()
{
    const Transition transition { Transitions::Resolve(_transitionSettings, TransitionProperty::Position) };
    _stripScroll = std::clamp(_stripScroll, 0.0f, getMaxStripScroll()); //a removed field or a wider strip leaves less to scroll.

    for(uSize index { 0 }; index < _fields.size(); ++index)
    {
        Field& field { _fields[index] };
        const Vector2 target { getFieldTarget(index) };
        const bool isDragged { _isDraggingField && _pressedItem == field._Item };

        if(!field._HasShown || isDragged)
        {
            field._Shown.Jump(target);
            field._HasShown = true;
            continue;
        }

        if(target == field._Shown.GetTarget())
            continue;

        field._Shown.Set(target, transition);
    }
}

uSize RetroFuturaGUI::ITab::slotAt(const f32 x) const
{
    if(_fields.empty())
        return 0;

    const Vector4 first { slotRect(0) };
    const f32
        width { getFieldWidth() },
        step { width + _fieldSpacing };

    if(0.0f >= step)
        return 0;

    const f32 slot { std::round((x - first._X - width * 0.5f) / step) };
    return static_cast<uSize>(std::clamp(slot, 0.0f, static_cast<f32>(_fields.size() - 1)));
}

bool RetroFuturaGUI::ITab::isInFieldArea(const Vector4& field) const
{
    const Vector4 area { getFieldArea() };
    return field._X + field._Z > area._X + 0.5f && field._X < area._X + area._Z - 0.5f; //half a pixel for rounding.
}

RetroFuturaGUI::Vector4 RetroFuturaGUI::ITab::getFieldArea() const
{
    const Vector4 strip { getStripRect() };

    if(!isOverflowing())
        return strip;

    //Between the arrows, a spacing from each.
    const Vector4
        left { scrollButtonRect(false) },
        right { scrollButtonRect(true) };
    const f32 areaLeft { left._X + left._Z };
    return Vector4(areaLeft, strip._Y, std::max(right._X - areaLeft, 0.0f), strip._W);
}

bool RetroFuturaGUI::ITab::isOverflowing() const
{
    const uSize count { getSlotCount() };
    const f32 fieldsWidth { _fieldSpacing + static_cast<f32>(count) * (getFieldWidth() + _fieldSpacing) };
    return fieldsWidth > getStripRect()._Z + 0.5f; //half a pixel for rounding.
}

f32 RetroFuturaGUI::ITab::getMaxStripScroll() const
{
    if(!isOverflowing())
        return 0.0f;

    const f32 fieldsWidth { _fieldSpacing + static_cast<f32>(getSlotCount()) * (getFieldWidth() + _fieldSpacing) };
    return std::max(fieldsWidth - getFieldArea()._Z, 0.0f);
}

void RetroFuturaGUI::ITab::scrollStrip(const f32 distance)
{
    _stripScroll = std::clamp(_stripScroll + distance, 0.0f, getMaxStripScroll());
}

void RetroFuturaGUI::ITab::scrollSlotIntoView(const uSize slot)
{
    if(!isOverflowing())
        return;

    //Measured along the fields from their start, as the scroll is
    const f32
        visibleWidth { getFieldArea()._Z },
        width { getFieldWidth() },
        left { static_cast<f32>(slot) * (width + _fieldSpacing) },
        right { left + width + 2.0f * _fieldSpacing };

    if(left < _stripScroll)
        _stripScroll = left;
    else if(right > _stripScroll + visibleWidth)
        _stripScroll = right - visibleWidth;

    scrollStrip(0.0f); //kept within its range
}

RetroFuturaGUI::Vector4 RetroFuturaGUI::ITab::scrollButtonRect(const bool isRight) const
{
    const Vector4 strip { getStripRect() };
    const f32
        fieldHeight { std::max(strip._W - _fieldSpacing, 0.0f) },
        size { std::min(_closeButtonSize, fieldHeight) },
        bottom { strip._Y + (fieldHeight - size) * 0.5f }; //centered on the fields, which stand on the strip's bottom edge

    if(isRight)
        return Vector4(strip._X + strip._Z - _fieldSpacing - size, bottom, size, size);

    return Vector4(strip._X + _fieldSpacing, bottom, size, size);
}

bool RetroFuturaGUI::ITab::hasHiddenFields(const bool isRight) const
{
    if(!isOverflowing())
        return false;

    return isRight ? _stripScroll < getMaxStripScroll() - 0.5f : 0.5f < _stripScroll;
}

void RetroFuturaGUI::ITab::scrollByWheel(const PointerState& pointer)
{
    if(!isOverflowing())
        return;

    if(!contains(getStripRect(), pointer._Position))
        return;

    //Toward the user or to the right shows the fields further on, a field per notch. A finger dragging the strip to the left
    //on a touch screen does too, as far as it moved
    const f32 notches { pointer._Wheel._X - pointer._Wheel._Y };

    if(0.0f == notches && 0.0f == pointer._Drag._X)
        return;

    scrollStrip(notches * (getFieldWidth() + _fieldSpacing) - pointer._Drag._X);
    WheelParts takenParts { WheelParts::None };

    if(0.0f != pointer._Wheel._X || 0.0f != pointer._Drag._X)
        takenParts = takenParts | WheelParts::Horizontal;

    if(0.0f != pointer._Wheel._Y)
        takenParts = takenParts | WheelParts::Vertical;

    Window::TakeWheel(_parentWindow, takenParts); //so nothing around the strip scrolls too
}

RetroFuturaGUI::Vector4 RetroFuturaGUI::ITab::closeButtonRect(const Vector4& field) const
{
    const f32
        size { std::min(_closeButtonSize, field._W) },
        margin { (field._W - size) * 0.5f }; //as far from the field's right edge as from its top and bottom

    return Vector4(field._X + field._Z - margin - size, field._Y + margin, size, size);
}

RetroFuturaGUI::Vector4 RetroFuturaGUI::ITab::titleRect(const Vector4& field) const
{
    const f32 left { field._X + _titlePadding };

    if(!showsCloseButtons())
        return Vector4(left, field._Y, std::max(field._X + field._Z - _titlePadding - left, 0.0f), field._W); //as far from the right edge as from the left

    const Vector4 closeButton { closeButtonRect(field) };
    return Vector4(left, field._Y, std::max(closeButton._X - _fieldSpacing - left, 0.0f), field._W);
}

void RetroFuturaGUI::ITab::drawFields()
{
    {
        //While they don't fit, the fields at the area's ends are cut at its edges
        std::optional<Shader::ClipScope> clip {};

        if(isOverflowing())
            clip.emplace(getFieldArea(), _position._Z, _projection);

        const uSize dragged { _isDraggingField ? indexOf(_pressedItem) : _kNoField };

        for(uSize index { 0 }; index < _fields.size(); ++index)
        {
            if(index == dragged)
                continue;

            drawField(index, _position._Z + _zStep * 2.0f);
        }

        if(_kNoField != dragged)
            drawField(dragged, _position._Z + _zStep * 5.0f); //over the others
    }

    drawScrollButtons(_position._Z + _zStep * 2.0f);
}

void RetroFuturaGUI::ITab::drawScrollButtons(const f32 z)
{
    if(!isOverflowing())
        return;

    for(const bool isRight : { false, true })
    {
        if(!hasHiddenFields(isRight))
            continue;

        drawScrollButton(isRight, z);
    }
}

void RetroFuturaGUI::ITab::drawScrollButton(const bool isRight, const f32 z)
{
    const Vector4 button { scrollButtonRect(isRight) };

    if(0.0f >= button._Z)
        return;

    const ScrollSide side { isRight ? ScrollSide::Right : ScrollSide::Left };
    ColorState state { _isEnabledFlag ? ColorState::Enabled : ColorState::Disabled };

    if(side == _hoveredScrollButton)
        state = ColorState::Hover;

    if(side == _pressedScrollButton)
        state = ColorState::Clicked;

    const Vector3 center { button._X + button._Z * 0.5f, button._Y + button._W * 0.5f, z };
    Background& background { _scrollButton.GetBackground() };

    if(isVisible(background.GetShownColors(state)))
    {
        background.SetColorState(state);
        background.SetSize(button.GetZW());
        background.SetPosition(center);
        background.Draw();
    }

    //The arrow points left; the right one is turned around.
    Icon& icon { _scrollButton.GetIcon() };
    icon.SetColorState(state);
    icon.SetSize(Vector2(button._Z * _closeIconScale));
    icon.SetRotation(Vector3(0.0f, 0.0f, isRight ? 180.0f : 0.0f));
    icon.SetPosition(center + Vector3(0.0f, 0.0f, _zStep));
    icon.Draw();
}

void RetroFuturaGUI::ITab::drawField(const uSize index, const f32 z)
{
    if(index >= _fields.size())
        return;

    const Field& field { _fields[index] };

    if(!field._Item)
        return;

    const Vector4 rect { fieldRect(index) };

    if(!isInFieldArea(rect))
        return;

    const bool selected { field._Item == _selectedItem };
    const ColorState state { fieldState(index) };
    drawFieldShape(rect, z, _fieldStyle, fieldStyleState(state, selected));
    drawTitle(field._TitleText.get(), rect, z + _zStep, colorFor(_titleColors, state, false));

    if(!showsCloseButtons())
        return;

    ColorState closeState { _isEnabledFlag ? ColorState::Enabled : ColorState::Disabled };

    if(index == _hoveredCloseButton)
        closeState = ColorState::Hover;

    if(index == _pressedCloseButton)
        closeState = ColorState::Clicked;

    drawCloseButton(rect, z + _zStep, closeState);
}

void RetroFuturaGUI::ITab::drawFieldShape(const Vector4& rect, const f32 z, Box& style, const ColorState state)
{
    const Vector3 center { rect._X + rect._Z * 0.5f, rect._Y + rect._W * 0.5f, z };
    const Vector2 size { rect._Z, rect._W };
    Background& background { style.GetBackground() };
    Border& border { style.GetBorder() };

    if(isVisible(background.GetShownColors(state)))
    {
        background.SetColorState(state);
        background.SetSize(size);
        background.SetPosition(center);
        background.Draw();
    }

    if(0.0f >= border.GetWidth() || !isVisible(border.GetShownColors(state)))
        return;

    border.SetColorState(state);
    border.SetSize(size);
    border.SetPosition(center + Vector3(0.0f, 0.0f, _zStep * 0.5f));
    border.Draw();
}

void RetroFuturaGUI::ITab::drawCloseButton(const Vector4& field, const f32 z, const ColorState state)
{
    const Vector4 button { closeButtonRect(field) };

    if(0.0f >= button._Z)
        return;

    const Vector3 center { button._X + button._Z * 0.5f, button._Y + button._W * 0.5f, z };
    Background& background { _closeButton.GetBackground() };

    if(isVisible(background.GetShownColors(state)))
    {
        background.SetColorState(state);
        background.SetSize(button.GetZW());
        background.SetPosition(center);
        background.Draw();
    }

    Icon& icon { _closeButton.GetIcon() };
    icon.SetColorState(state); //a state without colors shows the Enabled ones
    icon.SetSize(Vector2(button._Z * _closeIconScale)); //the cross keeps clear of the button's edges
    icon.SetPosition(center + Vector3(0.0f, 0.0f, _zStep));
    icon.Draw();
}

void RetroFuturaGUI::ITab::drawTitle(Text* title, const Vector4& field, const f32 z, const std::vector<Vector4>& colors)
{
    if(!title)
        return;

    const Vector4 area { titleRect(field) };

    if(0.0f >= area._Z)
        return;

    //The text is clipped to the area, so a long title ends at the close button
    title->SetParentSize(area.GetZW());
    title->SetPosition(Vector3(area._X + area._Z * 0.5f, area._Y + area._W * 0.5f, z));
    title->SetColors(colors);
    title->Draw();
}

void RetroFuturaGUI::ITab::applyTitleFont(Text* title) const
{
    if(!title)
        return;

    title->SetTextAlignment(TextAlignment::Left);

    //Until SetTitleFontFamily gives one, FontManager's default font, as a tooltip takes it, so a title never goes unseen
    const std::string& fontFamily { _titleFontFamily.empty() ? FontManager::GetDefaultFontFamily() : _titleFontFamily };

    if(fontFamily.empty())
        return;

    title->SetFontFamily(fontFamily, _titleFontSize, FontSizeUnit::Pixels, _titleFontSlant, _titleFontWeight);
}

RetroFuturaGUI::ColorState RetroFuturaGUI::ITab::fieldStyleState(const ColorState state, const bool selected)
{
    if(ColorState::Enabled != state)
        return state;

    return selected ? ColorState::Selected : ColorState::Enabled;
}

const std::vector<RetroFuturaGUI::Vector4>& RetroFuturaGUI::ITab::colorFor(const FieldColors& colors, const ColorState state, const bool selected)
{
    if(ColorState::Disabled == state)
        return colors._Disabled;

    if(selected)
        return colors._Selected;

    switch(state)
    {
        case ColorState::Hover:
            return colors._Hover;
        case ColorState::Clicked:
            return colors._Clicked;
        default:
            return colors._Enabled;
    }
}

std::vector<RetroFuturaGUI::Vector4>& RetroFuturaGUI::ITab::colorOf(FieldColors& colors, const ColorState state)
{
    switch(state)
    {
        case ColorState::Hover:
            return colors._Hover;
        case ColorState::Clicked:
            return colors._Clicked;
        case ColorState::Disabled:
            return colors._Disabled;
        default:
            return colors._Enabled;
    }
}

bool RetroFuturaGUI::ITab::isVisible(std::span<const Vector4> colors)
{
    return std::any_of(colors.begin(), colors.end(), [](const Vector4& color) { return 0.0f < color._A; });
}

bool RetroFuturaGUI::ITab::contains(const Vector4& rect, const Vector2& point)
{
    return point._X >= rect._X && point._X <= rect._X + rect._Z && point._Y >= rect._Y && point._Y <= rect._Y + rect._W;
}

void RetroFuturaGUI::ITab::setFieldStyleDefaults()
{
    Background& background { _fieldStyle.GetBackground() };
    background.SetBuiltInColors(styleKey(), std::array { Vector4(0.0f) }, ColorState::Enabled);
    background.SetBuiltInColors(styleKey(), std::array { Vector4(1.0f, 1.0f, 1.0f, 0.06f) }, ColorState::Hover);
    background.SetBuiltInColors(styleKey(), std::array { Vector4(1.0f, 1.0f, 1.0f, 0.1f) }, ColorState::Clicked);
    background.SetBuiltInColors(styleKey(), std::array { Vector4(0.0f) }, ColorState::Disabled);
    background.SetBuiltInColors(styleKey(), std::array { Vector4(0.086f, 0.086f, 0.1137f, 1.0f) }, ColorState::Selected); //a window's default background, so the selected field joins its content.
    background.SetBuiltInCornerRadii(styleKey(), Vector4(8.0f, 8.0f, 0.0f, 0.0f));

    Border& border { _fieldStyle.GetBorder() };
    border.SetBuiltInColors(styleKey(), std::array { Vector4(0.35f, 0.35f, 0.45f, 1.0f) }, ColorState::Enabled);
    border.SetBuiltInColors(styleKey(), std::array { Vector4(0.45f, 0.45f, 0.55f, 1.0f) }, ColorState::Hover);
    border.SetBuiltInColors(styleKey(), std::array { Vector4(0.5f, 0.5f, 0.6f, 1.0f) }, ColorState::Clicked);
    border.SetBuiltInColors(styleKey(), std::array { Vector4(0.25f, 0.25f, 0.3f, 1.0f) }, ColorState::Disabled);
    border.SetBuiltInColors(styleKey(), std::array { Vector4(0.35f, 0.35f, 0.45f, 1.0f) }, ColorState::Selected);
    border.SetBuiltInCornerRadii(styleKey(), Vector4(8.0f, 8.0f, 0.0f, 0.0f));
    border.SetBuiltInWidth(styleKey(), 0.0f); //no border until one is asked for.
}