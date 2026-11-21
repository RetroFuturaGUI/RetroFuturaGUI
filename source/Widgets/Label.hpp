#pragma once
#include "Text.hpp"
#include "IWidget.hpp"
#include "IClickable.hpp"
#include "WidgetText.hpp"

namespace RetroFuturaGUI
{
    //A text-based widget that shows information as text
    class Label final : public IWidget
    {
    public:
        /// @brief Constructs a Label widget under the given parent widget/window
        Label(std::string_view name, Projection* projection, IWidget* parentWidget, const WidgetTypeID parentWidgetTypeID, GLFWwindow* parentWindow);
        Label() = delete;
        Label(const Label&) = delete;
        Label(Label&&) = delete;
        auto operator =(const Label&) = delete;
        auto operator =(Label&&) = delete;
        ~Label() = default;

        /// @brief Draws the label text.
        void Draw() override;

        /// @brief Returns the widget's text Its string, font, colors and effects
        WidgetText& GetText();
        const WidgetText& GetText() const;

        /// @brief Scrolls the text through the label along its flow, in pixels per second. A horizontal text to
        ///        the left, a vertical one (SetFlow) upward, and the other way round for a negative speed. It starts where its
        ///        alignment places it, and once it has wholly left the label on one side it comes back in on the other, cut
        ///        off at the label's edges. 0 (the default) stops it and puts it back in place
        void SetScrollSpeed(const f32 pixelsPerSecond);

        /// @brief Returns how fast the text scrolls through the label, in pixels per second
        f32 GetScrollSpeed() const;

    protected:
        /// @brief Sets the size of the label.
        void applySize(const glm::vec3& size) override;

        /// @brief Sets the world position of the label.
        void applyPosition(const glm::vec3& position) override;

    private:
        void setColors(const ColorState state) override;

        WidgetText _text { &_projection };
    };
}