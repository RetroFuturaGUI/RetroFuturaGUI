#include "ExtendedComboBox.hpp"
#include "Surface.hpp"
#include <algorithm>

RetroFuturaGUI::ExtendedComboBox::ExtendedComboBox(std::string_view name, Projection* projection, IHierarchyNode* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow)
    : IDropDown(name, projection, parentWidget, parentWidgetTypeID, parentWindow)
{
    _widgetTypeID = WidgetTypeID::ExtendedComboBox;
    _isSelectableFlag = true;
    _preview.SetTransitionSettings(&_transitionSettings);
    useSubPartFlavors(_preview, StylePart::Preview);

    setColors(ColorState::Enabled);
}

void RetroFuturaGUI::ExtendedComboBox::SetDropDownPosition(const DropDownPosition position)
{
    _dropDownPosition = position;
    updateDropDownGeometry();
    updateItemGeometry();
}

void RetroFuturaGUI::ExtendedComboBox::Draw()
{
    if(!isLabelHidden())
    {
        _background.Draw();
        _border.Draw();
        drawDropDownArrow();

        //The rows are arbitrary widgets, so the closed box stands in for the selection with its own text
        updatePreviewTextGeometry();
        _preview.Draw();
    }

    showDropDownLater(); //drawn at the end of the frame, otherwise the widgets after this box would cover the list; also while it fades out
}

void RetroFuturaGUI::ExtendedComboBox::drawDropDown()
{
    _list.GetBackground().Draw();
    _list.GetBorder().Draw();

    updateItemGeometry(); //a move or a resize only reaches the panel, so every row is placed again before the list is drawn

    if(_dropDownItemHovered)
        _list.GetHighlight().Draw();

    uSize
        itemIndex { 0 },
        row { 0 };

    for(const auto& item : _itemWidgets)
    {
        if(getItemRow(itemIndex++, row) && item)
            item->DrawAtOpacity();
    }
}

const std::list<std::unique_ptr<RetroFuturaGUI::IWidget>>& RetroFuturaGUI::ExtendedComboBox::GetItems() const
{
    return _itemWidgets;
}

void RetroFuturaGUI::ExtendedComboBox::placeItemWidget(IWidget* item, const Vector3& center) const
{
    const Transitions::InstantScope instant { true }; //a container lays its widgets out at once, whatever transitions they have
    const Vector2 available { contentSize(getDropDownWidth()) }; //the rows span the open list which can be wider than the box
    const f32
        parentWidth { available._X },
        parentHeight { available._Y };
    item->SetSize(Vector3(available, 0.01f));
    item->SetPosition(center);

    switch(item->GetWidgetTypeID())
    {
        case WidgetTypeID::Label:
        {
            Label* label = dynamic_cast<Label*>(item);
            label->GetText().SetAlignment(_textAlignment);
            label->GetText().SetPadding(_textPadding);
        } break;
        case WidgetTypeID::Button:
        {
            Button* button = dynamic_cast<Button*>(item);
            button->GetText().SetAlignment(_textAlignment);
            button->GetText().SetPadding(_textPadding);
        } break;
        case WidgetTypeID::TextBox:
        {
            TextBox* textBox = dynamic_cast<TextBox*>(item);
            textBox->GetText().SetAlignment(_textAlignment);
            textBox->GetText().SetPadding(_textPadding);
        } break;
        case WidgetTypeID::Prefab:
        {
            Prefab* prefab = dynamic_cast<Prefab*>(item);

            if(!prefab)
                break;

            const f32
                imageWidth { std::min(parentHeight, parentWidth * 0.4f) },
                imageFraction { 0.0f < parentWidth ? imageWidth / parentWidth : 0.0f };

            //A ContextMenu row. Image, text and note. Another prefab keeps its own columns, since a different count would rebuild it
            if(3 == prefab->GetAxisDefinition()._ColumnDefinition.size() && 0.0f < imageFraction && 0.4f > imageFraction)
                prefab->SetColumnDefinition({ imageFraction, 0.6f, 0.4f - imageFraction });
        } break;
        case WidgetTypeID::ComboBox:
        {
            ComboBox* comboBox = dynamic_cast<ComboBox*>(item);
            comboBox->SetTextAlignment(_textAlignment);
            comboBox->SetTextPadding(_textPadding);
        } break;
        case WidgetTypeID::ExtendedComboBox:
        {
            ExtendedComboBox* extendedComboBox = dynamic_cast<ExtendedComboBox*>(item);
            extendedComboBox->SetTextAlignment(_textAlignment);
            extendedComboBox->SetTextPadding(_textPadding);
        } break;
        default: //the others only take the place
        break;
    }
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::ExtendedComboBox::contentSize(const f32 width) const
{
    const f32
        boxBorder { _border.GetWidth() },
        panelBorder { _list.GetBorder().GetWidth() },
        inset { (boxBorder > panelBorder ? boxBorder : panelBorder) * 2.0f };

    return Vector2
    (
        0.0f < width - inset ? width - inset : 0.0f,
        0.0f < _size._Y - inset ? _size._Y - inset : 0.0f
    );
}

bool RetroFuturaGUI::ExtendedComboBox::IsPointInsideOpenDropDown(const Vector2& point) const
{
    if(!_showDropDown)
        return false;

    return isPointInsideDropDown(point) || isPointInsideItemDropDown(point);
}

bool RetroFuturaGUI::ExtendedComboBox::isPointInsideItemDropDown(const Vector2& point) const
{
    uSize
        itemIndex { 0 },
        row { 0 };

    for(const auto& item : _itemWidgets)
    {
        if(!getItemRow(itemIndex++, row))
            continue;

        //only a row that is a drop down itself can have a list of its own standing outside this panel
        const IDropDown* dropDownItem { dynamic_cast<const IDropDown*>(item.get()) };

        if(dropDownItem && dropDownItem->IsPointInsideOpenDropDown(point))
            return true;
    }

    return false;
}

bool RetroFuturaGUI::ExtendedComboBox::keepSelectionCandidate(IWidget& widget)
{
    _rowWidgets.push_back(RowWidget { ._Widget = &widget, ._ItemIndex = _interactedItemIndex });
    return true;
}

RetroFuturaGUI::IWidget* RetroFuturaGUI::ExtendedComboBox::getInnerSelection() const
{
    const std::vector<IWidget*> widgets { getHighlightedRowWidgets() };

    if(widgets.empty())
        return nullptr;

    return widgets[std::min(_rowWidgetIndex, widgets.size() - 1)];
}

std::vector<RetroFuturaGUI::IWidget*> RetroFuturaGUI::ExtendedComboBox::getHighlightedRowWidgets() const
{
    std::vector<IWidget*> widgets {};

    if(!_showDropDown || !_dropDownItemHovered)
        return widgets;

    for(const RowWidget& rowWidget : _rowWidgets)
        if(_nthItemHovered == rowWidget._ItemIndex && rowWidget._Widget)
            widgets.push_back(rowWidget._Widget.Get());

    return widgets;
}

bool RetroFuturaGUI::ExtendedComboBox::isHighlightedRowOpen() const
{
    const IDropDown* dropDownItem { dynamic_cast<const IDropDown*>(getInnerSelection()) };
    return dropDownItem && dropDownItem->IsDropDownOpen();
}

bool RetroFuturaGUI::ExtendedComboBox::takeSelectionDirection(const SelectionDirection direction)
{
    const uSize widgetCount { getHighlightedRowWidgets().size() };

    if(SelectionDirection::Left == direction && 0 < _rowWidgetIndex)
        --_rowWidgetIndex;
    else if(SelectionDirection::Right == direction && _rowWidgetIndex + 1 < widgetCount)
        ++_rowWidgetIndex;

    const uSize previousItem { _nthItemHovered };
    const bool isTaken { IDropDown::takeSelectionDirection(direction) };

    if(previousItem != _nthItemHovered)
        _rowWidgetIndex = 0;

    return isTaken;
}

void RetroFuturaGUI::ExtendedComboBox::updatePreviewTextGeometry()
{
    //the same inset the rows get, so the closed box and the open list line their text up the same way
    _preview.SetSize(contentSize(getLabelWidth())); //left of the arrow, where a long text is cut off
    _preview.SetPosition(getLabelCenter());
    _preview.SetAlignment(_textAlignment);
    _preview.SetPadding(_textPadding);
}

void RetroFuturaGUI::ExtendedComboBox::applySize(const Vector3& size)
{
    IWidget::applySize(size);

    _background.SetSize(size.GetXY());
    _border.SetSize(size.GetXY());

    updateDropDownGeometry();
}

void RetroFuturaGUI::ExtendedComboBox::applyPosition(const Vector3& position)
{
    IWidget::applyPosition(position);

    _background.SetPosition(position);
    _border.SetPosition(position + Vector3(0.0f, 0.0f, _zStep));

    updateDropDownGeometry();
}

void RetroFuturaGUI::ExtendedComboBox::interact()
{
    performPendingRemoval(); //no slot of the removed items must run between frames
    followPointer();
    _rowWidgets.clear(); //the rows below offer theirs again

    if(!_showDropDown)
        return;

    updateItemGeometry(); //the rows are placed in the open list before they test the pointer
    uSize
        itemIndex { 0 },
        row { 0 };

    for(const auto& item : _itemWidgets)
    {
        if(!item)
        {
            ++itemIndex;
            continue;
        }

        _interactedItemIndex = itemIndex;

        if(getItemRow(itemIndex++, row))
        {
            item->Interact();
            continue;
        }

        IDropDown* dropDownItem { dynamic_cast<IDropDown*>(item.get()) };

        if(dropDownItem)
            dropDownItem->SetDropDownOpen(false);
    }
}

void RetroFuturaGUI::ExtendedComboBox::update()
{
    for(const auto& item : _itemWidgets)
    {
        if(!item)
            continue;

        item->Update();
    }
}

void RetroFuturaGUI::ExtendedComboBox::followPointer()
{
    const PointerState pointer { readPointer() };

    if(pointer._IsCaptured)
        return; //ScrollView above has taken the pointer

    const Vector2 mousePos { pointer._Position };
    const bool
        isMousePressed { pointer._LeftButtonPressed },
        pressedThisFrame { isMousePressed && !_wasClicked },
        releasedThisFrame { !isMousePressed && _wasClicked },
        isInsideBox { pointer._HasPosition && isPointInside(mousePos) },
        isInsideDropDown { pointer._HasPosition && _showDropDown && isPointInsideDropDown(mousePos) },
        //a row can be a drop down itself, and the list it opens stands outside this panel
        isInsideItemDropDown { pointer._HasPosition && _showDropDown && isPointInsideItemDropDown(mousePos) };
    _wasClicked = isMousePressed;
    scrollListByWheel(pointer, isInsideDropDown && !isInsideItemDropDown); //a row's own list takes its own wheel

    //Selected by the keys or a controller, it shows as hovered. Confirm opens the list and picks its highlighted row, which
    //the directions move, see IDropDown::takeSelectionDirection
    const bool hasSelection { isSelected() };
    const SelectionPress selectionPress { readSelectionPress() };

    //the open dropDown belongs to the widget, so hovering a row, or a list that row opened, still counts as hovering the ComboBox
    const bool isHovering { _isEnabledFlag && (isInsideBox || isInsideDropDown || isInsideItemDropDown || hasSelection) };

    //a row's own list stands on top, so the highlight must not follow the pointer through it
    if(!hasSelection)
        _dropDownItemHovered = isHovering && isInsideDropDown && !isInsideItemDropDown && hoveredItemIndex(mousePos, _nthItemHovered);

    if(isHovering) // hover
    {
        if(!hasSelection && (isInsideBox || _dropDownItemHovered))
            requestCursorIcon(PlatformBridge::CursorIcon::Hand);

        _whileHoverAsync.EmitAsync();
        _whileHover.Emit();
    }

    if(isHovering && !_mouseEnteredFlag) //enter
    {
        _mouseEnteredFlag = true;
        _onMouseEnterAsync.EmitAsync();
        _onMouseEnter.Emit();
        setColors(ColorState::Hover);
    }
    else if(!isHovering && _mouseEnteredFlag) //leave
    {
        _mouseEnteredFlag = false;
        _onMouseLeaveAsync.EmitAsync();
        _onMouseLeave.Emit();
        setColors(getRestingColorState());
    }

    if(releasedThisFrame || selectionPress._IsRelease) //release, wherever the button came up, because the press belonged to this widget
    {
        _onReleaseAsync.EmitAsync();
        _onRelease.Emit();

        if(isHovering)
            setColors(ColorState::Hover);
        else
            setColors(getRestingColorState());
    }

    if(!isHovering)
    {
        if(pressedThisFrame) //a press anywhere else puts the drop down away
        {
            _showDropDown = false;
            _dropDownItemHovered = false;
        }

        return;
    }

    if(!pressedThisFrame && !selectionPress._IsStart)
        return;

    /* The row's own list is what was pressed, so the row deals with it. This box stays out of the way: it neither
       selects nor toggles, and above all it does not read the press as one landing outside itself and close. */
    if(isInsideItemDropDown && !selectionPress._IsStart)
        return;

    if(selectionPress._IsStart && isHighlightedRowOpen())
        return;

    //click
    _onClickAsync.EmitAsync();
    _onClick.Emit();
    setColors(ColorState::Clicked);

    if(_dropDownItemHovered) //picking a row selects it
    {
        selectItem(_nthItemHovered);
        //_showDropDown = false;
        _dropDownItemHovered = hasSelection; //the pointer finds its row again, the keys and controllers keep theirs
        return;
    }

    if(selectionPress._IsStart && !_showDropDown)
    {
        openListForSelection();
        _rowWidgetIndex = 0;
        return;
    }

    setListOpen(!_showDropDown);
}

void RetroFuturaGUI::ExtendedComboBox::selectItem(const uSize index)
{
    if(index >= _itemWidgets.size())
        return;

    const bool indexChanged { index != _currentIndex };
    _currentIndex = index;
    _onItemClickedAsync.EmitAsync();
    _onItemClicked.Emit();

    if(!indexChanged)
        return;

    _onIndexChangedAsync.EmitAsync();
    _onIndexChanged.Emit();
}

void RetroFuturaGUI::ExtendedComboBox::applyColors(const ColorState state)
{
    IDropDown::applyColors(state);
    _background.SetColorState(state);
    _border.SetColorState(state);
    _preview.SetColorState(state);
}

void RetroFuturaGUI::ExtendedComboBox::updateItemGeometry()
{
    uSize row { 0 };

    if(getItemRow(_nthItemHovered, row))
        _list.GetHighlight().SetPosition(itemRowCenter(row) - Vector3(0.0f, 0.0f, _zStep));

    uSize itemIndex { 0 };

    for(const auto& item : _itemWidgets)
    {
        if(getItemRow(itemIndex++, row) && item)
            placeItemWidget(item.get(), itemRowCenter(row));
    }
}

void RetroFuturaGUI::ExtendedComboBox::RemoveItem(const uSize index)
{
    if(index >= _itemWidgets.size())
        return;

    std::unique_ptr<IWidget>& item { *std::next(_itemWidgets.begin(), static_cast<i64>(index)) };

    if(!item)
        return;

    //Kept alive until the next Interact, since one of its own slots may be running right now!
    _removedWidgets.push_back(std::move(item));
}

bool RetroFuturaGUI::ExtendedComboBox::isItemNameTaken(std::string_view name) const
{
    for(const std::unique_ptr<IWidget>& item : _itemWidgets)
        if(item && name == item->GetName())
            return true;

    return false;
}

void RetroFuturaGUI::ExtendedComboBox::performPendingRemoval()
{
    if(_removedWidgets.empty())
        return;

    uSize
        removedBeforeCount { 0 },
        index { 0 };
    bool isSelectedRemoved { false };

    for(const std::unique_ptr<IWidget>& item : _itemWidgets)
    {
        if(!item && index < _currentIndex)
            ++removedBeforeCount;
        else if(!item && index == _currentIndex)
            isSelectedRemoved = true;

        ++index;
    }

    _removedWidgets.clear();
    std::erase_if(_itemWidgets, [](const std::unique_ptr<IWidget>& item) { return !item; });
    _itemCount = _itemWidgets.size();
    _currentIndex -= removedBeforeCount;

    if(_itemCount <= _currentIndex)
        _currentIndex = 0 < _itemCount ? _itemCount - 1 : 0;

    _dropDownItemHovered = false; //the rows moved, so the pointer finds its row again
    clampListScroll();
    updateDropDownGeometry();

    if(0 == removedBeforeCount && !isSelectedRemoved)
        return;

    _onIndexChangedAsync.EmitAsync();
    _onIndexChanged.Emit();
}

void RetroFuturaGUI::ExtendedComboBox::SetFontFamily(std::string_view fontFamily, const f32 fontSize, const FontSizeUnit sizeUnit, const PlatformBridge::Fonts::Slant slant, const PlatformBridge::Fonts::Weight fontWeight)
{
    _fontFamily = fontFamily;
    _fontSize = FontManager::ToPixels(fontSize, sizeUnit);
    _slant = slant;
    _fontWeight = fontWeight;

    _preview.SetFontFamily(_fontFamily, _fontSize, FontSizeUnit::Pixels, _slant, _fontWeight);
    const std::string preview { _preview.GetString() };
    _preview.SetString(preview, false); //a font swap leaves the glyph mesh behind, so the text is laid out again

    for(const auto& item : _itemWidgets)
    {
        if(!item)
            continue;

        switch(item->GetWidgetTypeID())
        {
            case WidgetTypeID::Label:
            {
                Label* label = dynamic_cast<Label*>(item.get());
                label->GetText().SetFontFamily(_fontFamily, _fontSize, FontSizeUnit::Pixels, _slant, _fontWeight);
                label->GetText().SetString(label->GetText().GetString(), false);
            } break;
            case WidgetTypeID::Button:
            {
                Button* button = dynamic_cast<Button*>(item.get());
                button->GetText().SetFontFamily(_fontFamily, _fontSize, FontSizeUnit::Pixels, _slant, _fontWeight);
                button->GetText().SetString(button->GetText().GetString(), false);
            } break;
            case WidgetTypeID::TextBox:
            {
                TextBox* textBox = dynamic_cast<TextBox*>(item.get());
                textBox->GetText().SetFontFamily(_fontFamily, _fontSize, FontSizeUnit::Pixels, _slant, _fontWeight);
                textBox->SetValue<std::string_view>(textBox->GetText().GetString(), false);
            } break;
            /*case WidgetTypeID::Prefab:
            {
            
            } break;*/
            case WidgetTypeID::ComboBox:
            {
                ComboBox* comboBox = dynamic_cast<ComboBox*>(item.get());
                comboBox->SetFontFamily(_fontFamily, _fontSize, FontSizeUnit::Pixels, _slant, _fontWeight);
            } break;
            case WidgetTypeID::ExtendedComboBox:
            {
                ExtendedComboBox* extendedComboBox = dynamic_cast<ExtendedComboBox*>(item.get());
                extendedComboBox->SetFontFamily(_fontFamily, _fontSize, FontSizeUnit::Pixels, _slant, _fontWeight);
            } break;
            default:
                [[unlikely]]
            break;
        }
    }
}

RetroFuturaGUI::WidgetText& RetroFuturaGUI::ExtendedComboBox::GetPreview()
{
    return _preview;
}

const RetroFuturaGUI::WidgetText& RetroFuturaGUI::ExtendedComboBox::GetPreview() const
{
    return _preview;
}

void RetroFuturaGUI::ExtendedComboBox::SetTextAlignment(const TextAlignment alignment)
{
    _textAlignment = alignment;
    updateItemGeometry();
}

void RetroFuturaGUI::ExtendedComboBox::SetTextPadding(const f32 padding)
{
    _textPadding = padding;
    updateItemGeometry();
}