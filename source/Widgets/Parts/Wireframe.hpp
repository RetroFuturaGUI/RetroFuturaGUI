#pragma once
#include "IncludeHelper.hpp"
#include "Glow.hpp"
#include "StateFillStyle.hpp"

namespace RetroFuturaGUI
{
    /// @brief The lines along the edges of a Model's polygons, drawn on its surface: a quad of the model's file shows its four
    ///        edges and no diagonal. Their colors take every fill and gradient, per color state, and follow the Model's state.
    ///        White by default. Reached by GetWireframe(). model.GetWireframe().Show(true). Hidden until Show(true)
    class Wireframe final : public StateFillStyle
    {
    public:
        Wireframe();
        ~Wireframe() = default;

        /// @brief Sets how wide the lines are, in pixels. 2 by default. Under perspective they grow thinner with the distance,
        ///        as wide as set where the window's own plane lies
        void SetWidth(const f32 width);
        f32 GetWidth() const;

        /// @brief Returns the light around the lines, hidden until GetGlow().Show(true). It lies on the model's surface, full at
        ///        a line and fading out over its width, which shrinks with the distance as the lines do. It shows with the lines only
        Glow& GetGlow();
        const Glow& GetGlow() const;

    private:
        friend class Model; //draws it

        const FlavorEffect& pickFlavor(const FlavorPart& part) const override;
        void resolveNumbers() override;
        bool resetNumber(const EffectSetting setting) override;
        void colorStateChanged(const ColorState state) override;

        /// @brief The width shown now
        f32 getShownWidth() const;

        TransitionValue<f32> _width {};
        LayeredSetting<f32> _widthLayer {};
        Glow _glow {};
    };
}