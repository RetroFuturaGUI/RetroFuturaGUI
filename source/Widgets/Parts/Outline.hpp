#pragma once
#include "IncludeHelper.hpp"
#include "ShaderLayers.hpp"
#include "Text.hpp"
#include <array>
#include <span>
#include <string_view>
#include <vector>

namespace RetroFuturaGUI
{
    /// @brief The outline around every glyph of a widget's text. The WidgetText owns it and hands it out through GetOutline(), so
    ///        it is styled as button.GetText().GetOutline().SetWidth(...). Its width, colors and fill show its own value when
    ///        set, else the text's flavors' (FlavorPart::GetOutline), else the outline's default
    class Outline final
    {
    public:
        /// @param text The drawn text this outline goes around
        explicit Outline(Text& text);
        Outline() = delete;
        Outline(const Outline&) = delete;
        Outline(Outline&&) = delete;
        ~Outline() = default;
        auto operator =(const Outline&) = delete;
        auto operator =(Outline&&) = delete;

        /// @brief Sets how far the outline reaches out from every glyph, in pixels, over every flavor. 0, the default, draws no outline
        void SetWidth(const f32 width);

        /// @brief Returns how far the outline reaches out from every glyph (in pixels)
        f32 GetWidth() const;

        /// @brief Sets the colors shown in the given state, which win over every flavor. More than one color makes the fill a
        ///        gradient. No colors leave the state to the flavors and the default (black); a state none of them gives colors,
        ///        such as Selected, shows the Enabled ones
        void SetColors(std::span<const glm::vec4> colors, const ColorState state);

        /// @brief Returns the colors set on the outline itself for the given state, empty when unset
        const std::vector<glm::vec4>& GetColors(const ColorState state) const;

        /// @brief Returns the colors shown in a state: the outline's own, else its flavors', else its default; else the Enabled ones
        const std::vector<glm::vec4>& GetShownColors(const ColorState state) const;

        /// @brief Sets the fill type
        void SetFillType(const FillType fillType);

        /// @brief Returns the fill type that shows, whether it's its own, a flavor's, or Solid
        FillType GetFillType() const;

        /// @brief Sets the offset applied to the gradient's start position
        void SetGradientOffset(const f32 gradientOffset);

        /// @brief Returns the gradient's offset
        f32 GetGradientOffset() const;

        /// @brief Sets the speed at which the gradient animates
        void SetGradientAnimationSpeed(const f32 animationSpeed);

        /// @brief Returns the speed at which the gradient animates
        f32 GetGradientAnimationSpeed() const;

        /// @brief Sets the angle (degrees) of the linear shift
        void SetGradientDegree(const f32 degree);

        /// @brief Returns the angle (degrees) of the linear shift
        f32 GetGradientDegree() const;

        /// @brief Sets the speed at which the gradient rotates
        void SetGradientRotationSpeed(const f32 rotationSpeed);

        /// @brief Returns the speed at which the gradient rotates
        f32 GetGradientRotationSpeed() const;

        /// @brief Leaves a setting to the text's flavors and the outline's default (colors: set none instead). The width, the
        ///        fill type and the gradient settings apply; the other effect settings are ignored
        void ResetSetting(const EffectSetting setting);

        /// @brief Sets the outline's own image, stretched across the whole text behind its fill, whose alpha decides how much of it shows. 0 shows no image
        /// @bechaml internal
        void SetImageTextureID(const u32 textureID);

        /// @brief Returns the outline's own image, 0 for none
        u32 GetImageTextureID() const;

        /// @brief Sets the outline's own image from the image file at path (UTF-8), loaded through ResourceManager when it
        ///        isn't yet. A file that can't be read shows no image
        void SetImage(std::string_view path);

        /// @brief Sets how far the image stays clear of the text's edges per side (in pixels)
        void SetImagePadding(const f32 padding);

        /// @brief Returns how far the image stays clear of the text's edges per side (in pixels)
        f32 GetImagePadding() const;

        /// @brief Sets how the image is laid across the text. Stretched, the default, or keeping its proportions
        void SetImageFit(const ImageFit fit);

        /// @brief Returns how the image is laid across the text
        ImageFit GetImageFit() const;

        /// @brief Shows the colors of the given state. Called by the WidgetText when its widget is hovered, pressed, selected, enabled or disabled
        void SetColorState(const ColorState state);

    private:
        friend class WidgetText; //hands it the text's flavors.

        /// @brief Has the outline take unset values from the text's flavors, and takes them now
        void followFlavors(const std::vector<u32>* flavors, const StylePart part);

        /// @brief Takes every setting through the layers again.
        void restyle();

        /// @brief Hands the width and the fill settings that changed through the layers to the drawn outline
        void resolveSettings();

        /// @brief The text's flavors, empty for a text no flavor styles
        std::span<const u32> getFlavors() const;

        Text& _text;
        std::array<std::vector<glm::vec4>, ColorStateCount>
            _ownColors {}, //per ColorState, in its order
            _builtInColors {};
        ColorState _colorState { ColorState::Enabled };
        const std::vector<u32>* _flavors { nullptr }; //the widget's flavors, kept by the widget. nullptr for a text no flavor styles
        StylePart _stylePart { StylePart::Text }; //which of a flavor's parts it takes its values from
        LayeredSetting<f32> _widthLayer {};
        LayeredSetting<FillType> _fillTypeLayer {};
        LayeredSetting<f32>
            _gradientDegreeLayer {},
            _gradientOffsetLayer {},
            _gradientAnimationSpeedLayer {},
            _gradientRotationSpeedLayer {};
    };
}