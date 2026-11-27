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
        ///        alignment places it, and once it has wholly left the label on one side it comes back in on the other. While it
        ///        scrolls it is cut off the text's padding inside the edges it runs through, so it stays clear of a border there.
        ///        0 (the default) stops it and puts it back in place. The speed set wins over the label's flavors'
        void SetScrollSpeed(const f32 pixelsPerSecond);

        /// @brief Leaves the scroll speed to the label's flavors; without one the text stands still again
        void ResetScrollSpeed();

        /// @brief Returns how fast the text scrolls through the label, in pixels per second
        f32 GetScrollSpeed() const;

        /// @brief Sets whether the scrolling text repeats: drawn again behind itself, SetScrollRepeatGap after its end, so the
        ///        label never runs empty, like a news ticker. Off by default. The choice set wins over the label's flavors'
        /// @bechaml setter
        /// @bechaml name ScrollRepeat
        void EnableScrollRepeat(const bool enable);

        /// @brief Leaves the scroll repeat to the label's flavors; without one the text doesn't repeat
        void ResetScrollRepeat();

        /// @brief Returns whether the scrolling text repeats behind itself
        bool IsScrollRepeatEnabled() const;

        /// @brief Sets the room, in pixels, between the end of the repeating text and its next repeat. 0 by default; a
        ///        negative value counts as 0. The gap set wins over the label's flavors'
        void SetScrollRepeatGap(const f32 gap);

        /// @brief Leaves the scroll repeat gap to the label's flavors; without one it is 0
        void ResetScrollRepeatGap();

        /// @brief Returns the room between the end of the repeating text and its next repeat, in pixels
        f32 GetScrollRepeatGap() const;

        /// @brief Sets whether the text scrolls only while it doesn't fit the label: longer along its flow than the label
        ///        holds inside the text's padding. While it fits it stands where its alignment places it. Off by default. The
        ///        choice set wins over the label's flavors'
        /// @bechaml setter
        /// @bechaml name ScrollWhenCut
        void EnableScrollWhenCut(const bool enable);

        /// @brief Leaves scrolling only while cut to the label's flavors; without one the text scrolls whenever it has a speed
        void ResetScrollWhenCut();

        /// @brief Returns whether the text scrolls only while it doesn't fit the label
        bool IsScrollWhenCutEnabled() const;

    protected:
        /// @brief Sets the size of the label.
        void applySize(const glm::vec3& size) override;

        /// @brief Sets the world position of the label.
        void applyPosition(const glm::vec3& position) override;

    private:
        void applyColors(const ColorState state) override;

        /// @brief Hands the text the label's own scroll settings, else its flavors', else none
        void resolveWidgetSettings() override;

        WidgetText _text { &_projection };

    //Scroll: what the label sets itself, which wins over its flavors
        std::optional<f32>
            _ownScrollSpeed {},
            _ownScrollRepeatGap {};
        std::optional<bool>
            _ownScrollRepeat {},
            _ownScrollWhenCut {};
    };
}