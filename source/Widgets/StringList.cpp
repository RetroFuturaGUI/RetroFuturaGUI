#include "StringList.hpp"
#include "Surface.hpp"
#include <algorithm>

RetroFuturaGUI::StringList::StringList(std::string_view name, Projection* projection, IHierarchyNode* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow)
    : IWidget(name, projection, parentWidget, parentWidgetTypeID, parentWindow),
      _itemText([this](const ItemTextLayout& layout) { applyItemLayout(layout); })
{
    _widgetTypeID = WidgetTypeID::StringList;
    useSubPartFlavors(_itemText, StylePart::ItemText);
}

void RetroFuturaGUI::StringList::Draw()
{
    _itemText.followFlavors(); //a font, alignment or padding a flavor changed lays the items out again
    const std::vector<glm::vec4>& colors { _itemText.GetShownColors(_shownState) }; //read every draw, so a changed color shows at once

    for(const std::unique_ptr<Text>& item : _items)
    {
        if(!item)
            continue;

        item->SetColors(colors);
        item->Draw();
    }
}

void RetroFuturaGUI::StringList::SetItems(std::span<const std::string_view> items)
{
    _items.clear();

    for(const std::string_view item : items)
        _items.push_back(createItem(item));

    placeItems();
}

void RetroFuturaGUI::StringList::RemoveItem(const uSize index)
{
    if(_items.size() <= index)
        return;

    _items.erase(_items.begin() + static_cast<std::ptrdiff_t>(index));
    placeItems();
}

void RetroFuturaGUI::StringList::ClearItems()
{
    _items.clear();
}

std::string_view RetroFuturaGUI::StringList::GetItem(const uSize index) const
{
    if(_items.size() <= index)
        return {};

    const std::unique_ptr<Text>& item { _items[index] };

    if(!item)
        return {};

    return item->GetTextUTF8();
}

uSize RetroFuturaGUI::StringList::GetItemCount() const
{
    return _items.size();
}

void RetroFuturaGUI::StringList::SetColumns(const uSize columnCount)
{
    _columnCount = std::max<uSize>(columnCount, 1);
    placeItems();
}

uSize RetroFuturaGUI::StringList::GetColumns() const
{
    return _columnCount;
}

void RetroFuturaGUI::StringList::SetFlow(const ItemFlow flow)
{
    _flow = flow;
    placeItems();
}

RetroFuturaGUI::StringList::ItemFlow RetroFuturaGUI::StringList::GetFlow() const
{
    return _flow;
}

RetroFuturaGUI::ItemTextStyle& RetroFuturaGUI::StringList::GetItemText()
{
    return _itemText;
}

const RetroFuturaGUI::ItemTextStyle& RetroFuturaGUI::StringList::GetItemText() const
{
    return _itemText;
}

void RetroFuturaGUI::StringList::applySize(const Vector3& size)
{
    IWidget::applySize(size);
    placeItems();
}

void RetroFuturaGUI::StringList::applyPosition(const Vector3& position)
{
    IWidget::applyPosition(position);
    placeItems();
}

void RetroFuturaGUI::StringList::applyColors(const ColorState state)
{
    _shownState = ColorState::Disabled == state ? ColorState::Disabled : ColorState::Enabled;
}

void RetroFuturaGUI::StringList::setItemText(const uSize index, std::string text)
{
    if(_items.size() <= index)
        return;

    const std::unique_ptr<Text>& item { _items[index] };

    if(!item)
        return;

    if(text == item->GetTextUTF8())
        return; //unchanged, so it isn't shaped again: values set every frame cost nothing while they stay.

    item->SetTextUTF8(text);
}

void RetroFuturaGUI::StringList::addItemText(std::string text)
{
    _items.push_back(createItem(text));
    placeItems();
}

std::unique_ptr<RetroFuturaGUI::Text> RetroFuturaGUI::StringList::createItem(std::string_view text)
{
    std::unique_ptr<Text> item { std::make_unique<Text>(&_projection) };
    applyFont(*item);
    item->SetTextUTF8(text);
    return item;
}

void RetroFuturaGUI::StringList::applyItemLayout(const ItemTextLayout& layout)
{
    const bool isFontChanged { layout._FontFamily.value_or(_fontFamily) != _fontFamily || layout._FontSize.value_or(_fontSize) != _fontSize
        || layout._Slant.value_or(_slant) != _slant || layout._Weight.value_or(_fontWeight) != _fontWeight };
    _fontFamily = layout._FontFamily.value_or(_fontFamily);
    _fontSize = layout._FontSize.value_or(_fontSize);
    _slant = layout._Slant.value_or(_slant);
    _fontWeight = layout._Weight.value_or(_fontWeight);
    _alignment = layout._Alignment.value_or(_alignment);
    _padding = layout._Padding.value_or(_padding);

    if(isFontChanged && !_fontFamily.empty())
    {
        for(const std::unique_ptr<Text>& item : _items)
        {
            if(!item)
                continue;

            applyFont(*item);
            item->SetTextUTF8(std::string(item->GetTextUTF8())); //a font swap leaves the glyph mesh behind, so the text is laid out again.
        }
    }

    placeItems();
}

void RetroFuturaGUI::StringList::applyFont(Text& text) const
{
    if(_fontFamily.empty())
        return; //no family set anywhere: the text keeps the default font.

    text.SetFontFamily(_fontFamily, _fontSize, FontSizeUnit::Pixels, _slant, _fontWeight);
}

void RetroFuturaGUI::StringList::placeItems()
{
    const uSize rowCount { getRowCount() };

    if(0 == rowCount)
        return;

    const glm::vec2
        cellSize { _size._X / static_cast<f32>(_columnCount), _size._Y / static_cast<f32>(rowCount) },
        topLeft { _position._X - _size._X * 0.5f, _position._Y + _size._Y * 0.5f }; //y runs up the layout.

    for(uSize index = 0; _items.size() > index; ++index)
    {
        const std::unique_ptr<Text>& item { _items[index] };

        if(!item)
            continue;

        const uSize
            row { ItemFlow::Down == _flow ? index % rowCount : index / _columnCount },
            column { ItemFlow::Down == _flow ? index / rowCount : index % _columnCount };

        item->SetParentSize(cellSize);
        item->SetPosition(glm::vec3(topLeft.x + (static_cast<f32>(column) + 0.5f) * cellSize.x, topLeft.y - (static_cast<f32>(row) + 0.5f) * cellSize.y, _position._Z));
        item->SetTextAlignment(_alignment);
        item->SetTextPadding(_padding);
    }
}

uSize RetroFuturaGUI::StringList::getRowCount() const
{
    return (_items.size() + _columnCount - 1) / _columnCount;
}