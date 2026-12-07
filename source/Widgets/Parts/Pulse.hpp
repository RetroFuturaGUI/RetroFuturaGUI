#pragma once
#include "IncludeHelper.hpp"
#include <span>

namespace RetroFuturaGUI
{
    /// @brief Scales a whole 3D line graph around the box's middle by a bound level, such as an audio's loudness, as the graph
    ///        lays its points out each frame, without touching its data (by 1 + level * amount). The graph owns it and hands it out
    ///        through GetPulse(). Shown by default
    class Pulse final
    {
    public:
        Pulse() = default;
        Pulse(const Pulse&) = delete;
        Pulse(Pulse&&) = delete;
        ~Pulse() = default;
        auto operator =(const Pulse&) = delete;
        auto operator =(Pulse&&) = delete;

        /// @brief Shows or hides the pulse: hidden, the graph keeps its size
        /// @bechaml setter
        /// @bechaml name Shown
        void Show(const bool show);

        /// @brief Returns whether the pulse scales the graph
        bool IsShown() const;

        /// @brief Binds the level, the mean of the values when there are several. It isn't copied but read every frame, so it
        ///        may change in place, and must stay valid while it is bound. An empty span scales nothing
        void SetLevel(std::span<const f32> level);

        /// @brief Sets how much a level of 1 grows the graph. 0.15 by default (15 % larger)
        void SetAmount(const f32 amount);

        /// @brief Returns how much a level of 1 grows the graph
        f32 GetAmount() const;

    //Called by the owning graph
        /// @brief The factor the graph scales by now, 1 while hidden or without a level
        f32 getScale() const;

    private:
        std::span<const f32> _level {};
        f32 _amount { 0.15f };
        bool _isShown { true };
    };
}