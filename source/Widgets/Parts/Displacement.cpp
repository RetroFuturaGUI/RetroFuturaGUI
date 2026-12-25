#include "Displacement.hpp"
#include <algorithm>
#include <cmath>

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

f32 RetroFuturaGUI::Displacement::offsetAt(const Vector2& place) const
{
    if(_values.empty())
        return 0.0f;

    const uSize
        columnCount { 0 == _columnCount ? _values.size() : (std::min)(_columnCount, _values.size()) },
        rowCount { _values.size() / columnCount };

    const Vector2 position { Vector2::Clamp(place, Vector2(0.0f), Vector2(1.0f)) * Vector2(static_cast<f32>(columnCount - 1), static_cast<f32>(rowCount - 1)) };
    const uSize
        column { (std::min)(static_cast<uSize>(position._X), columnCount - 1) },
        row { (std::min)(static_cast<uSize>(position._Y), rowCount - 1) },
        nextColumn { (std::min)(column + 1, columnCount - 1) },
        nextRow { (std::min)(row + 1, rowCount - 1) };
    const Vector2 blend { position - Vector2(static_cast<f32>(column), static_cast<f32>(row)) };
    const f32
        top { std::lerp(_values[row * columnCount + column], _values[row * columnCount + nextColumn], blend._X) },
        bottom { std::lerp(_values[nextRow * columnCount + column], _values[nextRow * columnCount + nextColumn], blend._X) };

    return std::lerp(top, bottom, blend._Y) * _amount;
}