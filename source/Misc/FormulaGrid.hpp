#pragma once
#include "IncludeHelper.hpp"
#include "ValueGrid.hpp"
#include <functional>
#include <utility>
#include <vector>

namespace RetroFuturaGUI
{
    class Window;

    /// @brief What a FormulaGrid's formula reads for each of its values. Where the value lies in the grid
    struct FormulaGridVariables
    {
        f32
            _Column { 0.0f }, //0 at the first column, 1 at the last
            _Row { 0.0f };    //0 at the first row, 1 at the last
    };

    /// @brief A grid of values worked out from a formula once a frame, such as a sine for a graph to show while no track plays.
    ///        A scene holds one in markup as <FormulaGrid Values="…">, whose formula Roux turns into C++. Construct and destroy
    ///        it on the windows' thread
    /// @bechaml source FormulaGrid
    class FormulaGrid final
    {
    public:
        /// @brief Joins the grids the first window's Update keeps current
        FormulaGrid();
        FormulaGrid(const FormulaGrid&) = delete;
        FormulaGrid(FormulaGrid&&) = delete;
        ~FormulaGrid();
        auto operator =(const FormulaGrid&) = delete;
        auto operator =(FormulaGrid&&) = delete;

        /// @brief Sets how many rows the grid has, 1 by default. Its values move, so bind them again after it
        /// @bechaml name Rows
        void SetRowCount(const uSize rowCount);

        /// @brief Returns how many rows the grid has.
        uSize GetRowCount() const;

        /// @brief Sets how many values a row has, 2 by default. Its values move, so bind them again after it
        /// @bechaml name Columns
        void SetColumnCount(const uSize columnCount);

        /// @brief Returns how many values a row has
        uSize GetColumnCount() const;

        /// @brief Sets the formula every value is worked out from, once a frame, given where the value lies. Without one the
        ///        values are 0.
        void SetValues(std::function<f32(const FormulaGridVariables&)> formula);

        /// @brief The values, row by row. They change in place once a frame, so a graph can be bound to them once. They stay
        ///        valid until SetRowCount or SetColumnCount
        /// @bechaml value
        ValueGrid GetValues() const;

    private:
        friend class Window; //updates every grid once a frame

        /// @brief Works every value out from the formula again
        void update();

        /// @brief Updates every grid alive
        static void updateAll();

        void resize();

        std::function<f32(const FormulaGridVariables&)> _formula {};
        std::vector<f32> _values {};
        uSize
            _rowCount { 1 },
            _columnCount { 2 };
        static inline std::vector<FormulaGrid*> _grids {};
    };
}