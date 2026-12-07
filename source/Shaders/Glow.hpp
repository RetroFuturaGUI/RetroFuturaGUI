#pragma once
#include "IncludeHelper.hpp"
#include "StateFillStyle.hpp"
#include "Flash.hpp"

namespace RetroFuturaGUI
{
    class Text;
    class GlowRectangle;
    class Border;
    class Background;

    /// @brief Light around a background, a border or a text: full at their edge and fading outward over its width. A border
    ///        glows from its outer edge, and from its inner edge too while the widget has a gap between border and background.
    ///        Its colors take every fill and gradient, per color state like the part it glows around, and follow that part's
    ///        state. Enabled is white at three quarters opacity by default. Reached by GetGlow():
    ///        button.GetBorder().GetGlow().Show(true). Hidden until Show(true)
    class Glow final : public StateFillStyle
    {
    public:
        Glow();
        ~Glow() = default;

        /// @brief Sets how far the glow reaches out of the edge, in pixels, fading from full at the edge to nothing there. 8 by
        ///        default. A text renders its glow's glyphs once per width, so a text's width is best not changed every frame
        void SetWidth(const f32 width);
        f32 GetWidth() const;

        /// @brief Returns the glow's flash, which runs its opacity and radius through steps while the widget is in a color state
        Flash& GetFlash();
        const Flash& GetFlash() const;

        /// @brief Has a level widen the glow. Drawn widthAtFull wider at a level of 1, as an audio's loudness
        ///        (AudioPlayback::GetLevel), read every frame, the mean of the values when there are several. It isn't copied,
        ///        so it must stay valid while it is set. An empty span ends it. A text's glow, which renders its glyphs once per
        ///        width, is best left without one
        /// @bechaml name Level
        /// @bechaml group Level LevelWidth
        void SetLevel(std::span<const f32> level, const f32 widthAtFull);

    private:
        const FlavorEffect& pickFlavor(const FlavorPart& part) const override;
        void resolveNumbers() override;
        bool resetNumber(const EffectSetting setting) override;
        void colorStateChanged(const ColorState state) override;
        std::span<const glm::vec4> getDrawnColors() override;

        friend class Text; //draws it
        friend class GlowRectangle; //draws it
        friend class LineDiagram;
        friend class Line3dGraph; //draws it around its lines
        friend class SvgImage; //draws it
        friend class Model; //draws its wireframe's
        friend class Border; //draw it.
        friend class Background;
        friend class Graph; //draws it around its bars

        /// @brief The width shown now
        f32 getShownWidth() const;

        /// @brief The width drawn now: the one shown, grown by the flash and the level
        f32 getDrawnWidth() const;

        /// @brief Whether the glow draws now. While it's shown, or while its flash runs
        bool isDrawn() const;

        /// @brief Whether the glow may draw once its state comes: shown, or with a flash. A text builds its glyphs for it ahead
        bool mayBeDrawn() const;

        /// @brief How far the width has come toward the one set. A text crossfades its glow glyphs by it
        f32 getGlyphProgress() const;

        TransitionValue<f32> _width {};
        LayeredSetting<f32>
            _widthLayer {}; //the numbers through the style layers. The transition values above show them
        Flash _flash {};
        std::span<const f32> _level {};
        f32 _levelWidth { 0.0f };
    };
}