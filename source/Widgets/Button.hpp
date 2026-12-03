#pragma once
#include "IWidget.hpp"
#include "IClickable.hpp"
#include "Background.hpp"
#include "Border.hpp"
#include "Icon.hpp"
#include "WidgetText.hpp"
#include <string_view>

namespace RetroFuturaGUI
{
    //A widget that triggers actions
    class Button final : public IWidget, public IClickable
    {
    public:
        /// @brief Constructs a Button widget under the given parent widget/window
        Button(std::string_view name, Projection* projection, IWidget* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow);
        Button() = delete;
        Button(const Button&) = delete;
        Button(Button&&) = delete;
        auto operator =(const Button&) = delete;
        auto operator =(Button&&) = delete;
        ~Button() = default;

        /// @brief Draws the button, including its background, border and label text
        void Draw() override;

        /// @brief Returns the button's background
        Background& GetBackground();
        const Background& GetBackground() const;

        /// @brief Returns the button's border
        Border& GetBorder();
        const Border& GetBorder() const;

        /// @brief Returns the widget's text: its string, font, colors and effects
        WidgetText& GetText();
        const WidgetText& GetText() const;

        /// @brief Shows the SVG at iconPath (UTF-8) in the button's middle, over its text, in place of the one before; an empty
        ///        path shows none. The whole drawing takes the icon's colors per state (GetIcon().SetColors), white until set
        void SetIconPath(std::string_view iconPath);

        /// @brief Sets how much of the button's shorter side the icon takes, its aspect ratio kept. 0.5 by default
        void SetIconScale(const f32 scale);

        /// @brief Returns how much of the button's shorter side the icon takes
        f32 GetIconScale() const;

        /// @brief Returns the icon SetIconPath shows: its colors per state and their fill
        Icon& GetIcon();
        const Icon& GetIcon() const;

    protected:
        /// @brief Sets the size of the button.
        void applySize(const glm::vec3& size) override;

        /// @brief Sets the world position of the button.
        void applyPosition(const glm::vec3& position) override;

        /// @brief The background's skew, so a slanted button takes presses where it's drawn.
        f32 getShapeSkew() const override;

    private:
        void interact() override;
        void applyColors(const ColorState state) override;

        /// @brief Sizes the icon to its share of the button's shorter side and centers it, drawn sharp at that size
        void placeIcon();

        Background _background { &_projection };
        Border _border { &_projection };
        WidgetText _text { &_projection };
        Icon _icon { nullptr, {}, SvgPathFill {}, IconColors { ._Enabled = { glm::vec4(1.0f) }, ._Disabled = {}, ._Clicked = {}, ._Hover = {}, ._Selected = {} } }; //the whole drawing, by the empty path name.
        f32 _iconScale { 0.5f };
    };
}