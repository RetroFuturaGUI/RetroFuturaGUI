#include "Displacement.hpp"
#include <algorithm>

void RetroFuturaGUI::Displacement::Show(const bool show)
{
    _isShown = show;
}

bool RetroFuturaGUI::Displacement::IsShown() const
{
    return _isShown;
}

void RetroFuturaGUI::Displacement::SetData(std::span<const f32> values)
{
    _values = values;
    _columnCount = 0;
}

void RetroFuturaGUI::Displacement::SetData(const ValueGrid& grid)
{
    _values = grid._Values;
    _columnCount = grid._ColumnCount;
}

void RetroFuturaGUI::Displacement::SetAmount(const f32 amount)
{
    _amount = amount;
}

f32 RetroFuturaGUI::Displacement::GetAmount() const
{
    return _amount;
}

void RetroFuturaGUI::Displacement::SetDirection(const DisplacementDirection direction)
{
    _direction = direction;
}

RetroFuturaGUI::DisplacementDirection RetroFuturaGUI::Displacement::GetDirection() const
{
    return _direction;
}

bool RetroFuturaGUI::Displacement::isMoving() const
{
    return _isShown && !_values.empty() && 0.0f != _amount;
}

f32 RetroFuturaGUI::Displacement::offsetAt(const glm::vec2& place) const
{
    if(_values.empty())
        return 0.0f;

    const uSize
        columnCount { 0 == _columnCount ? _values.size() : (std::min)(_columnCount, _values.size()) },
        rowCount { _values.size() / columnCount };

    const glm::vec2 position { glm::clamp(place, glm::vec2(0.0f), glm::vec2(1.0f)) * glm::vec2(static_cast<f32>(columnCount - 1), static_cast<f32>(rowCount - 1)) };
    const uSize
        column { (std::min)(static_cast<uSize>(position.x), columnCount - 1) },
        row { (std::min)(static_cast<uSize>(position.y), rowCount - 1) },
        nextColumn { (std::min)(column + 1, columnCount - 1) },
        nextRow { (std::min)(row + 1, rowCount - 1) };
    const glm::vec2 blend { position - glm::vec2(static_cast<f32>(column), static_cast<f32>(row)) };
    const f32
        top { glm::mix(_values[row * columnCount + column], _values[row * columnCount + nextColumn], blend.x) },
        bottom { glm::mix(_values[nextRow * columnCount + column], _values[nextRow * columnCount + nextColumn], blend.x) };

    return glm::mix(top, bottom, blend.y) * _amount;
}