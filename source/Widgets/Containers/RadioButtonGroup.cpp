#include "RadioButtonGroup.hpp"
#include "Surface.hpp"
#include "WidgetText.hpp"
#include "IWidget.hpp"
#include "IncludeHelper.hpp"
#include "RadioButton.hpp"
#include "config.hpp"
#include <algorithm>
#include <array>
#include <cstddef>
#include <glm/ext/vector_int2_sized.hpp>
#include <print>
#include <string>
#include <utility>
#include <memory>

RetroFuturaGUI::RadioButtonGroup::RadioButtonGroup(std::string_view name, Projection* projection, IWidget* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow)
    : IWidget(name, projection, parentWidget, parentWidgetTypeID, parentWindow)
{
    _widgetTypeID = WidgetTypeID::RadioButtonGroup;
    _background.SetBuiltInColors(styleKey(), std::array { glm::vec4(0.0f) }, ColorState::Enabled); //a group showed no background before it had one.
    useBorderGap(&_background, &_border);
    useFlavors(&_background, &_border, &_text);
    _text.SetTransitionSettings(&_transitionSettings);
    _background.SetTransitionSettings(&_transitionSettings);
    _border.SetTransitionSettings(&_transitionSettings);
}

void RetroFuturaGUI::RadioButtonGroup::Draw()
{
    _background.Draw();
    _border.Draw();
    _text.Draw();

    for(const auto& row : _grid)
        for(const auto& column: row)
        {
            if(!column._RadioButton)
                continue;

            column._RadioButton->DrawAtOpacity();
            column._RadioButton->GetLabel().DrawAtOpacity();
        }
}

void RetroFuturaGUI::RadioButtonGroup::interact()
{
    _removedWidgets.clear(); //no slot of theirs runs between frames

    for(const auto& row : _grid)
        for(const auto& column: row)
        {
            if(!column._RadioButton)
                continue;

            column._RadioButton->Interact();
            column._RadioButton->GetLabel().Interact();
        }
}

void RetroFuturaGUI::RadioButtonGroup::update()
{
    for(const auto& row : _grid)
        for(const auto& column: row)
        {
            if(!column._RadioButton)
                continue;

            column._RadioButton->Update();
            column._RadioButton->GetLabel().Update();
        }

    //A button's size or its label's text may have changed since the last layout, set in any order
    for(const auto& row : _grid)
        for(const GridCell& cell : row)
            if(getContentWidths(cell) != cell._LaidOutWidths)
            {
                updateGridLayout();
                return;
            }
}

void RetroFuturaGUI::RadioButtonGroup::applySize(const Vector3& size)
{
    IWidget::applySize(size);
    updateLabelLayout();
    updateGridLayout();
}

void RetroFuturaGUI::RadioButtonGroup::applyPosition(const Vector3& position)
{
    IWidget::applyPosition(position);
    updateLabelLayout();
    updateGridLayout();
}

void RetroFuturaGUI::RadioButtonGroup::DeselectOthers(RadioButton* activeRadioButton)
{
    for(auto& row : _grid)
        for(auto& column : row)
        {
            if(!column._RadioButton)
                continue;
            
            if(column._RadioButton.get() != activeRadioButton)
                column._RadioButton->SetValue(false, false);
        }
}

RetroFuturaGUI::RadioButton* RetroFuturaGUI::RadioButtonGroup::AddRadioButton(std::string_view name, const glm::i64vec2& index)
{
    if(0 > index.x || 0 > index.y || static_cast<uSize>(index.x) >= _grid.size() || static_cast<uSize>(index.y) >= _grid[static_cast<uSize>(index.x)].size())
    {
        std::println("ERROR::RADIOBUTTONGROUP::CELL_OUT_OF_RANGE::{}::{}::[{},{}]", _name, name, index.x, index.y);
        return nullptr;
    }

    GridCell& cell { _grid[static_cast<uSize>(index.x)][static_cast<uSize>(index.y)] };

    if(cell._RadioButton)
    {
        std::println("ERROR::RADIOBUTTONGROUP::CELL_TAKEN::{}::{}::[{},{}]", _name, name, index.x, index.y);
        return nullptr;
    }

    if(findCell(name))
    {
        std::println("ERROR::RADIOBUTTONGROUP::RADIOBUTTON_NAME_TAKEN::{}::{}", _name, name);
        return nullptr;
    }

    const std::string radioButtonName { name };
    cell._RadioButton = std::make_unique<RadioButton>(radioButtonName, &_projection, this, _widgetTypeID, _parentWindow, this);
    updateGridLayout();
    return cell._RadioButton.get();
}

void RetroFuturaGUI::RadioButtonGroup::SetLabel(std::string_view name, std::string_view label, const bool emitSignal)
{
    GridCell* cell { findCell(name) };

    if(!cell)
    {
        std::println("ERROR::RADIOBUTTONGROUP::NO_CELL_FOUND::{}::{}", _name, name);
        return;
    }

    cell->_RadioButton->GetLabel().GetText().SetString(label, emitSignal);
    updateGridLayout();
}

bool RetroFuturaGUI::RadioButtonGroup::RemoveRadioButton(std::string_view name)
{
    GridCell* cell { findCell(name) };

    if(!cell)
        return false;

    releaseCell(*cell);
    return true;
}

RetroFuturaGUI::RadioButton* RetroFuturaGUI::RadioButtonGroup::GetRadioButton(std::string_view name) const
{
    const GridCell* cell { findCell(name) };

    if(!cell)
        return nullptr;

    return cell->_RadioButton.get();
}

RetroFuturaGUI::Label* RetroFuturaGUI::RadioButtonGroup::GetRadioButtonLabel(std::string_view radioButtonName) const
{
    const GridCell* cell { findCell(radioButtonName) };

    if(!cell)
        return nullptr;

    return &cell->_RadioButton->GetLabel();
}

RetroFuturaGUI::RadioButtonGroup::GridCell* RetroFuturaGUI::RadioButtonGroup::findCell(std::string_view name)
{
    return const_cast<GridCell*>(std::as_const(*this).findCell(name));
}

const RetroFuturaGUI::RadioButtonGroup::GridCell* RetroFuturaGUI::RadioButtonGroup::findCell(std::string_view name) const
{
    for(const auto& row : _grid)
        for(const GridCell& cell : row)
            if(cell._RadioButton && name == cell._RadioButton->GetName())
                return &cell;

    return nullptr;
}

void RetroFuturaGUI::RadioButtonGroup::releaseCell(GridCell& cell)
{
    //Kept alive until the next Interact, since one of the button's own slots may be running right now. Its label goes with it.
    if(cell._RadioButton)
        _removedWidgets.push_back(std::move(cell._RadioButton));
}

void RetroFuturaGUI::RadioButtonGroup::updateLabelLayout()
{
    if(_text.GetString().empty()) //if no label, draw solid border
    {
        _background.SetSize(glm::vec2(_size._X, _size._Y));
        _background.SetPosition(_position);
        _border.SetSize(glm::vec2(_size._X, _size._Y));
        _border.SetPosition(_position + glm::vec3(0.0f, 0.0f, 0.01f));
        _text.SetSize(glm::vec2(_size._X, _size._Y));
        _border.SetGaps(std::span<BorderGap>());
        return;
    }

    f32 
        glyphHeight { _text.GetElement().GetHeight() },
        textPadding { _text.GetPadding() },
        textWidth { _text.GetWidth() };

    //The top edge comes down by half the caption's height, so the caption centered on it stays inside the group. The bottom
    //edge stays where it is
    glm::vec2 newSize { _size._X, _size._Y - glyphHeight * 0.5f };
    glm::vec3 newPos { _position._X, _position._Y - glyphHeight * 0.25f, _position._Z + 0.01f };
    _background.SetSize(newSize);
    _background.SetPosition(glm::vec3(newPos.x, newPos.y, _position._Z));
    _border.SetSize(newSize);
    _border.SetPosition(newPos);
    _text.SetSize(newSize);

    // single top border's edge gap, sized to fit the label (+ padding on both sides)
    BorderGap textGap {
        ._Edge = BorderEdge::Top,
        ._Offset = _textLeftPadding,
        ._Length = textWidth + textPadding * 2.0f,
        ._AnchorFarCorner = false,
        ._Repeat = 1,
        ._CutsBackground = true //the caption sits in the gap over whatever lies behind the group.
    };

    _border.SetGaps(std::span<BorderGap>(&textGap, 1));
    _text.SetAlignment(TextAlignment::Center);
    _text.SetPosition(glm::vec3(
        newPos.x - newSize.x * 0.5f + _textLeftPadding + textGap._Length * 0.5f,
        newPos.y + newSize.y * 0.5f,
        newPos.z + 0.01f)
    );
}
void RetroFuturaGUI::RadioButtonGroup::SetAxisDefinitions(std::span<const f32> rowDefinitions, std::span<const f32> columnDefinitions)
{
    _rowDefinitions.assign(rowDefinitions.begin(), rowDefinitions.end());
    _columnDefinitions.assign(columnDefinitions.begin(), columnDefinitions.end());

    //Cells the new grid still has keep their buttons; the others give theirs up
    for(uSize row { 0 }; row < _grid.size(); ++row)
        for(uSize column { 0 }; column < _grid[row].size(); ++column)
            if(row >= _rowDefinitions.size() || column >= _columnDefinitions.size())
                releaseCell(_grid[row][column]);

    _grid.resize(_rowDefinitions.size());

    for(std::vector<GridCell>& row : _grid)
        row.resize(_columnDefinitions.size());

    updateGridLayout();
}

const std::vector<f32>& RetroFuturaGUI::RadioButtonGroup::GetRowDefinitions() const
{
    return _rowDefinitions;
}

const std::vector<f32>& RetroFuturaGUI::RadioButtonGroup::GetColumnDefinitions() const
{
    return _columnDefinitions;
}

void RetroFuturaGUI::RadioButtonGroup::SetGridContentAlignment(const TextAlignment alignment)
{
    _gridContentAlignment = alignment;
    updateGridLayout();
}

RetroFuturaGUI::TextAlignment RetroFuturaGUI::RadioButtonGroup::GetGridContentAlignment() const
{
    return _gridContentAlignment;
}

void RetroFuturaGUI::RadioButtonGroup::updateGridLayout()
{
    const Transitions::InstantScope instant { true }; //a container lays its widgets out at once, whatever transitions they have
    const f32 leftX { _position._X - _size._X * 0.5f };
    f32 cursorY { _position._Y + _size._Y * 0.5f };

    for(uSize row { 0 }; row < _rowDefinitions.size(); ++row)
    {
        const f32 rowHeight { _rowDefinitions[row] * _size._Y };
        f32 cursorX { leftX };

        for(uSize column { 0 }; column < _columnDefinitions.size(); ++column)
        {
            const f32 columnWidth { _columnDefinitions[column] * _size._X };
            GridCell& cell { _grid[row][column] };
            cell._Size = glm::vec2(columnWidth, rowHeight);
            cell._Position = glm::vec2(cursorX + columnWidth * 0.5f, cursorY - rowHeight * 0.5f);

            // RadioButton + label sit side by side separated by the label's text padding)
            cell._LaidOutWidths = getContentWidths(cell);
            const f32 
                radioWidth { cell._LaidOutWidths.x },
                gap { cell._LaidOutWidths.y },
                textWidth { cell._LaidOutWidths.z },
                combinedWidth { radioWidth + gap + textWidth };
            f32 combinedLeft { cell._Position.x - combinedWidth * 0.5f }; // Center (default)

            if(_gridContentAlignment == TextAlignment::Left)
                combinedLeft = cell._Position.x - cell._Size.x * 0.5f + _border.GetWidth() + _borderPadding;
            else if(_gridContentAlignment == TextAlignment::Right)
                combinedLeft = cell._Position.x + cell._Size.x * 0.5f - combinedWidth + _border.GetWidth() + _borderPadding;

            if(cell._RadioButton)
                cell._RadioButton->SetPosition(glm::vec3(combinedLeft + radioWidth * 0.5f, cell._Position.y, _position._Z + 0.02f));

            if(cell._RadioButton)
            {
                cell._RadioButton->GetLabel().GetText().SetAlignment(TextAlignment::Center);
                cell._RadioButton->GetLabel().SetPosition(glm::vec3(combinedLeft + radioWidth + gap + textWidth * 0.5f, cell._Position.y, _position._Z + 0.03f));
            }

            cursorX += columnWidth;
        }

        cursorY -= rowHeight;
    }
}

glm::vec3 RetroFuturaGUI::RadioButtonGroup::getContentWidths(const GridCell& cell)
{
    if(!cell._RadioButton)
        return glm::vec3(0.0f);

    const Label& label { cell._RadioButton->GetLabel() };
    return glm::vec3(cell._RadioButton->GetSize()._X, label.GetText().GetPadding(), label.GetText().GetWidth());
}

void RetroFuturaGUI::RadioButtonGroup::SetGridContentPadding(const f32 pixels)
{
    _borderPadding = pixels;
    updateGridLayout();
}

f32 RetroFuturaGUI::RadioButtonGroup::GetGridContentPadding() const
{
    return _borderPadding;
}

void RetroFuturaGUI::RadioButtonGroup::SetLabelLeftPadding(const f32 pixels)
{
    _textLeftPadding = pixels;
    updateLabelLayout();
}

f32 RetroFuturaGUI::RadioButtonGroup::GetLabelLeftPadding() const
{
    return _textLeftPadding;
}

RetroFuturaGUI::Background& RetroFuturaGUI::RadioButtonGroup::GetBackground()
{
    return _background;
}

const RetroFuturaGUI::Background& RetroFuturaGUI::RadioButtonGroup::GetBackground() const
{
    return _background;
}

RetroFuturaGUI::Border& RetroFuturaGUI::RadioButtonGroup::GetBorder()
{
    return _border;
}

const RetroFuturaGUI::Border& RetroFuturaGUI::RadioButtonGroup::GetBorder() const
{
    return _border;
}

RetroFuturaGUI::WidgetText& RetroFuturaGUI::RadioButtonGroup::GetText()
{
    return _text;
}

const RetroFuturaGUI::WidgetText& RetroFuturaGUI::RadioButtonGroup::GetText() const
{
    return _text;
}