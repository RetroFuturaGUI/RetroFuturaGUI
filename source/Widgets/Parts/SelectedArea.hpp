#pragma once
#include "IncludeHelper.hpp"
#include "Plane.hpp"
#include "StyledPart.hpp"
#include "ShaderLayers.hpp"
#include <span>
#include <vector>

namespace RetroFuturaGUI
{
    /// @brief The highlight behind an editable text's selection. The widget owns it and hands it out through GetSelectedArea(),
    ///        so it is styled as textBox.GetSelectedArea().SetColors(...)
    class SelectedArea final : public IStyledPart
    {
    public:
        /// @brief One box of the highlight. A stretch of selected text drawn without a break
        struct LineArea
        {
            glm::vec2
                _Center { 0.0f },
                _Size { 0.0f };
        };

        explicit SelectedArea(Projection* projection);
        SelectedArea() = delete;
        SelectedArea(const SelectedArea&) = delete;
        SelectedArea(SelectedArea&&) = delete;
        ~SelectedArea() = default;
        auto operator =(const SelectedArea&) = delete;
        auto operator =(SelectedArea&&) = delete;

        /// @brief Sets the highlight color(s), over every flavor. None leave them to the widget's flavors and the built-in ones
        void SetColors(std::span<const glm::vec4> colors);

        /// @brief Returns the highlight color(s) set on the highlight itself, empty when unset
        const std::vector<glm::vec4>& GetColors() const;

        /// @brief Sets the fill type (solid, linear/radial/huestar gradient)
        void SetFillType(const FillType fillType);

        /// @brief Returns the fill type that shows, whether it's its own, a flavor's, or Solid
        FillType GetFillType() const;

        /// @brief Sets the speed at which the gradient animates over time
        void SetGradientAnimationSpeed(const f32 speed);

        /// @brief Returns the speed at which the gradient animates over time
        f32 GetGradientAnimationSpeed() const;

        /// @brief Sets the offset applied to the gradient's start position
        void SetGradientOffset(const f32 gradientOffset);

        /// @brief Returns the offset applied to the gradient's start position
        f32 GetGradientOffset() const;

        /// @brief Sets the angle of the linear gradient, in degrees
        void SetGradientDegree(const f32 degree);

        /// @brief Returns the angle of the linear gradient, in degrees
        f32 GetGradientDegree() const;

        /// @brief Sets the speed at which the gradient rotates over time
        void SetGradientRotationSpeed(const f32 rotationSpeed);

        /// @brief Returns the speed at which the gradient rotates over time
        f32 GetGradientRotationSpeed() const;

        /// @brief Sets the corner rounding radii
        void SetCornerRadii(const glm::vec4& radii);

        /// @brief Returns the corner rounding radii that show
        glm::vec4 GetCornerRadii() const;

        /// @brief Leaves a fill setting to the widget's flavors and the built-in look (colors: set none instead)
        void ResetSetting(const StyleSetting setting);

    //Called by the owning widget
        /// @brief Draws one box per area, at the depth SetPosition gave
        void Draw(std::span<const LineArea> areas);

        /// @brief Places the highlight. Only its depth lasts: Draw places every box
        void SetPosition(const glm::vec3& position);

        /// @brief Has the colors move to new values over the widget's transitions
        void SetTransitionSettings(const TransitionSettings* settings);

    //Called by the widget that owns the part, which alone holds a StyleKey
        /// @brief Sets the built-in highlight colors. The widget type's own look, which everything else overrides
        void SetBuiltInColors(const StyleKey& key, std::span<const glm::vec4> colors);

    private:
        void restyle() override;

        /// @brief Hands the plane the colors and the fill settings that changed through the layers
        void applyStyle();

        Plane _plane;
        LayeredColors _colors {}; //its colors are its Enabled ones
        LayeredSetting<FillType> _fillTypeLayer {};
        LayeredSetting<f32>
            _gradientAnimationSpeedLayer {},
            _gradientOffsetLayer {},
            _gradientDegreeLayer {},
            _gradientRotationSpeedLayer {};
        LayeredSetting<glm::vec4> _cornerRadiiLayer {};
    };
}