#pragma once
#include "IncludeHelper.hpp"
#include "StateFillStyle.hpp"
#include "Flash.hpp"

namespace RetroFuturaGUI
{
    class Text;
    class InnerGlowRectangle;
    class Border;
    class Background;

    /// @brief Light inside a background, a border's outline or a text's glyphs: full at their edges and fading inward over
    ///        its width, drawn over them. Set off by a distance at an angle, the edges it is measured from move with it, so
    ///        it gathers on the edges facing away from that direction: in a dark color it is an inner shadow. Its colors take
    ///        every fill and gradient, per color state like the part it belongs to, and follow that part's state; Enabled is
    ///        white at 60 % opacity by default. Reached by GetInnerGlow(): button.GetBackground().GetInnerGlow().Show(true)
    ///        Hidden until Show(true)
    class InnerGlow final : public StateFillStyle
    {
    public:
        InnerGlow();
        ~InnerGlow() = default;

        /// @brief Sets how far the inner glow reaches in from the edge, in pixels, fading from full at the edge to nothing
        ///        there. 6 by default. A text renders its inner glow's glyphs once per width and offset, so a text's are best
        ///        not changed every frame
        void SetWidth(const f32 width);
        f32 GetWidth() const;

        /// @brief Sets the direction the edges it is measured from are moved in, in degrees: 0 to the right, counterclockwise
        ///        as the gradients turn. 315 (the default) moves them to the bottom right, so an inner shadow lies along the top
        ///        and left edges, as under light from the top left
        void SetDegree(const f32 degree);
        f32 GetDegree() const;

        /// @brief Sets how far the edges it is measured from are moved, in pixels. 0 (the default) glows evenly from every edge
        void SetDistance(const f32 distance);
        f32 GetDistance() const;

    //Called by the part it belongs to
        /// @brief Returns how far the edges are moved, in pixels with y up, from the degree and the distance
        glm::vec2 GetOffset() const;

        /// @brief Returns the inner glow's flash, which runs its opacity and reach through steps while the widget is in color state
        Flash& GetFlash();
        const Flash& GetFlash() const;

    private:
        const FlavorEffect& pickFlavor(const FlavorPart& part) const override;
        void resolveNumbers() override;
        bool resetNumber(const EffectSetting setting) override;
        void colorStateChanged(const ColorState state) override;
        std::span<const glm::vec4> getDrawnColors() override;

        friend class Text; //draws it.
        friend class InnerGlowRectangle; //draws it.
        friend class Border; //draw it.
        friend class Background;

        /// @brief The values shown now, on their way to the ones set
        f32 getShownWidth() const;
        glm::vec2 getShownOffset() const;

        /// @brief The width drawn now: the one shown, grown by the flash
        f32 getDrawnWidth() const;

        /// @brief Whether the inner glow draws now: while it's shown, or while its flash runs
        bool isDrawn() const;

        /// @brief Whether the inner glow may draw once its state comes: shown, or with a flash. A text builds its glyphs for it ahead
        bool mayBeDrawn() const;

        /// @brief How far the width and the offset have come toward the ones set, the slowest of them. A text crossfades
        ///        its inner glow glyphs by it
        f32 getGlyphProgress() const;

        TransitionValue<f32>
            _width {},
            _degree {},
            _distance {};
        LayeredSetting<f32>
            _widthLayer {},
            _degreeLayer {},
            _distanceLayer {}; //the numbers through the style layers. The transition values above show them
        Flash _flash {};
    };
}