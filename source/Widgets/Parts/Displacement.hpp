#pragma once
#include "IncludeHelper.hpp"
#include "ValueGrid.hpp"
#include <span>

namespace RetroFuturaGUI
{
    /// @brief Which way a line graph's Displacement moves its points
    enum class DisplacementDirection : u32
    {
        Up,     //along the Y axis
        Outward //away from the box's middle axis, the vertical line through its middle, in the X-Z plane
    };

    /// @brief Moves a 3D graph's points by bound values as the graph lays them out each frame, such as an audio's frequency
    ///        bands, without touching the graph's data. A line's point takes the values at its place along the line, the first
    ///        at its start, the last at its end. A surface's point the values at its place across the surface as a grid. Both
    ///        blend between the values, so the values needn't be as many as the points. The graph owns it and hands it out
    ///        through GetDisplacement() (Shown by default)
    class Displacement final
    {
    public:
        Displacement() = default;
        Displacement(const Displacement&) = delete;
        Displacement(Displacement&&) = delete;
        ~Displacement() = default;
        auto operator =(const Displacement&) = delete;
        auto operator =(Displacement&&) = delete;

        /// @brief Shows or hides the displacement. Hidden, the points lie where their data puts them
        /// @bechaml setter
        /// @bechaml name Shown
        void Show(const bool show);

        /// @brief Returns whether the displacement moves the points
        bool IsShown() const;

        /// @brief Binds the values, one row of them. They aren't copied but read every frame, so they may change in place, and
        ///        must stay valid while they are bound. An empty span moves nothing
        void SetData(std::span<const f32> values);

        /// @brief Binds a grid of values, which a surface spreads across itself. Its columns along X, its rows along Z. A line
        ///        reads its first row
        void SetData(const ValueGrid& grid);

        /// @brief Sets how far a value of 1 moves a point, in the axes' values. 0.25 by default
        void SetAmount(const f32 amount);

        /// @brief Returns how far a value of 1 moves a point, in the axes' values
        f32 GetAmount() const;

        /// @brief Sets which way a line graph's points move. Up (the default) or outward. A surface's move up
        void SetDirection(const DisplacementDirection direction);

        /// @brief Returns which way a line graph's points move
        DisplacementDirection GetDirection() const;

    //Called by the owning graph
        /// @brief Whether it moves anything. Shown, with values and an amount
        bool isMoving() const;

        /// @brief How far a point moves at its place across the grid, from 0 to 1 along a row and from 0 to 1 down the rows,
        ///        blended between the values around it, times the amount
        f32 offsetAt(const glm::vec2& place) const;

    private:
        std::span<const f32> _values {};
        uSize _columnCount { 0 }; //0: every value is one row
        f32 _amount { 0.25f };
        DisplacementDirection _direction { DisplacementDirection::Up };
        bool _isShown { true };
    };
}