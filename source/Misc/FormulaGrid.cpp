#include "FormulaGrid.hpp"
#include <algorithm>

RetroFuturaGUI::FormulaGrid::FormulaGrid()
{
    _grids.push_back(this);
    resize();
}

RetroFuturaGUI::FormulaGrid::~FormulaGrid()
{
    std::erase(_grids, this);
}

void RetroFuturaGUI::FormulaGrid::SetRowCount(const uSize rowCount)
{
    _rowCount = (std::max)(rowCount, uSize { 1 });
    resize();
}

uSize RetroFuturaGUI::FormulaGrid::GetRowCount() const
{
    return _rowCount;
}

void RetroFuturaGUI::FormulaGrid::SetColumnCount(const uSize columnCount)
{
    _columnCount = (std::max)(columnCount, uSize { 1 });
    resize();
}

uSize RetroFuturaGUI::FormulaGrid::GetColumnCount() const
{
    return _columnCount;
}

void RetroFuturaGUI::FormulaGrid::SetValues(std::function<f32(const FormulaGridVariables&)> formula)
{
    _formula = std::move(formula);
    update();
}

RetroFuturaGUI::ValueGrid RetroFuturaGUI::FormulaGrid::GetValues() const
{
    return ValueGrid { ._Values = _values, ._ColumnCount = _columnCount };
}

void RetroFuturaGUI::FormulaGrid::update()
{
    if(!_formula)
        return;

    for(uSize row { 0 }; row < _rowCount; ++row)
    {
        for(uSize column { 0 }; column < _columnCount; ++column)
        {
            const FormulaGridVariables variables
            {
                ._Column = 1 < _columnCount ? static_cast<f32>(column) / static_cast<f32>(_columnCount - 1) : 0.0f,
                ._Row = 1 < _rowCount ? static_cast<f32>(row) / static_cast<f32>(_rowCount - 1) : 0.0f
            };
            _values[row * _columnCount + column] = _formula(variables);
        }
    }
}

void RetroFuturaGUI::FormulaGrid::updateAll()
{
    for(FormulaGrid* grid : _grids)
    {
        if(!grid)
            continue;

        grid->update();
    }
}

void RetroFuturaGUI::FormulaGrid::resize()
{
    _values.assign(_rowCount * _columnCount, 0.0f);
    update();
}
#