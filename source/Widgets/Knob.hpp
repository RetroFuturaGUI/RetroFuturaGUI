#pragma once
#include "config.hpp"
#include "IRangedSingleValue.hpp"

namespace RetroFuturaGUI
{
    /// @brief A round dial, set by turning it
    class Knob final : public IRangedSingleValue
    {
    public:
        /// @brief Constructs the Knob
        Knob(std::string_view name, Projection* projection, IWidget* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow);
        ~Knob() = default;
        Knob(const Knob&) = delete;
        Knob(Knob&&) = delete;
        auto operator =(const Knob&) = delete;
        auto operator =(Knob&&) = delete;

        /// @brief Draws the Knob
        void Draw() override;

        /// @brief Sets how far the knob turns from the minimum to the maximum, in degrees. 1 to 320, 320 by default. The gap stays centered at the bottom
        void SetSweep(const f32 degrees);

        /// @brief Returns how far the knob turns from the minimum to the maximum, in degrees
        f32 GetSweep() const;

        /// @brief Returns how far the indicator is turned from the top, in degrees, clockwise positive. -sweep / 2 at the start of the turn, sweep / 2 at its end
        f32 GetAngle() const;

    protected:
        /// @brief Makes the background and the border round and places the indicator on its arc at the value
        void alignElementsToTrack() override;

    private:
        void interact() override;
        void applyColors(const ColorState state) override;
        bool takeSelectionDirection(const SelectionDirection direction) override;

        /// @brief Turns the knob toward the point, as far as its sweep goes. A point in the gap keeps the end the knob is nearer. A point close to the middle, where the direction jumps, changes nothing
        /// @return Whether the value changed
        bool turnToward(const glm::vec2& point);

        /// @brief Steps the value by the wheel's whole notches while the pointer is over the knob, and takes the wheel from the containers around it
        void turnByWheel(const PointerState& pointer);

        /// @brief The disc's diameter: the smaller side
        f32 getDiameter() const;

        bool isPointOnDisc(const glm::vec2& point) const;

        static constexpr f32
            _maximumSweep { 320.0f },
            _deadZone { 0.15f };
        f32
            _sweep { _maximumSweep },
            _wheelRest { 0.0f }; //the part of a notch a touchpad scrolled that hasn't made a step yet
        bool
            _isTurning { false },
            _wasButtonDown { false };
    };
}