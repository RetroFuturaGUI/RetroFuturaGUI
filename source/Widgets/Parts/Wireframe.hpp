#pragma once
#include "IncludeHelper.hpp"
#include "Glow.hpp"
#include "StateFillStyle.hpp"

namespace RetroFuturaGUI
{
    /// @brief Which edges a wireframe shows of a mesh drawn as lines alone, without its texture or color
    enum class WireframeEdges : u32
    {
        Visible, //those the mesh's own surface doesn't hide, as if it were solid
        All      //every edge, the back ones through the front
    };

    /// @brief The lines along the edges of a Model's polygons, drawn on its surface. A quad of the model's file shows its four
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

        /// @brief Sets which edges show where the mesh is drawn as lines alone (ModelDrawMask::Wireframe without Texture or
        ///        Color). Those its invisible surface doesn't hide (WireframeEdges::Visible, the default), or all of them. Over a
        ///        drawn surface, the surface hides the back ones either way
        void SetEdges(const WireframeEdges edges);

        /// @brief Returns which edges show where the mesh is drawn as lines alone
        WireframeEdges GetEdges() const;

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
        WireframeEdges _edges { WireframeEdges::Visible };
    };
}