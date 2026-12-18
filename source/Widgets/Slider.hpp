#pragma once
#include "Texture.hpp"
#include "config.hpp"
#include <glm/ext/vector_int2_sized.hpp>
#include <memory>
#include <span>
#include "IRangedSingleValue.hpp"

namespace RetroFuturaGUI
{
    // A slider which value can be set by dragging its indicator
    class Slider final : public IRangedSingleValue
    {
    public:
    /// @brief Constructs the Slider
        Slider(std::string_view name, Projection* projection, IWidget* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow);
        ~Slider() = default;
        Slider(const Slider&) = delete;
        Slider(Slider&&) = delete;
        auto operator =(const Slider&) = delete;
        auto operator =(Slider&&) = delete;

        /// @brief Draws the Slider
        void Draw() override;

    private:
        void interact() override;
        bool isInsideIndicator(const glm::vec2& mousePos);
        bool takeSelectionDirection(const SelectionDirection direction) override;
        void applyColors(const ColorState state) override;

    // Settings
        bool
            _isDraggingIndicator { false },
            _wasButtonDown { false };
    };
}