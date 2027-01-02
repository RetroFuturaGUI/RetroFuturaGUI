#pragma once
#include "IncludeHelper.hpp"
#include "Vector4.hpp"
#include <array>
#include <span>

namespace RetroFuturaGUI
{
    /// @brief Changes a text's glyphs by bound values
    class GlyphPulse final
    {
    public:
        GlyphPulse() = default;
        GlyphPulse(const GlyphPulse&) = delete;
        GlyphPulse(GlyphPulse&&) = delete;
        ~GlyphPulse() = default;
        auto operator =(const GlyphPulse&) = delete;
        auto operator =(GlyphPulse&&) = delete;

        static constexpr uSize _MaxValueCount { 64 }; //what a draw takes. More values are averaged down to it

        /// @brief Shows or hides the pulse. Hidden the glyphs rest
        /// @bechaml setter
        /// @bechaml name Shown
        void Show(const bool show);

        /// @brief Returns whether the pulse changes the glyphs
        bool IsShown() const;

        /// @brief Binds the values. They aren't copied but read every frame, so they may change in place, and must stay valid
        ///        while they are bound. An empty span changes nothing
        void SetData(std::span<const f32> values);

        /// @brief Sets how much a value of 1 grows a glyph around its middle. 0.5 by default (50 % larger)
        void SetScaleAmount(const f32 amount);

        /// @brief Returns how much a value of 1 grows a glyph
        f32 GetScaleAmount() const;

        /// @brief Sets how far a value of 1 turns a glyph around its middle, in degrees counterclockwise. 0 by default
        void SetRotateAmount(const f32 degrees);

        /// @brief Returns how far a value of 1 turns a glyph (degrees)
        f32 GetRotateAmount() const;

        /// @brief Sets the color a glyph's fill blends toward a value of 1. Its alpha is how far it blends, so the
        ///        fill keeps its own. None by default (an alpha of 0). Emoji take it as far as they take the fill's color
        void SetPeakColor(const Vector4& color);

        /// @brief Returns the color a glyph's fill blends toward
        const Vector4& GetPeakColor() const;

        /// @brief Sets how much of the text's glow and inner glow depends on the values. 0 is the default, which leaves them as they
        ///        are. At 1 a glyph's glows are dark at a value of 0 and as bright as they are set at 1. Their width stays
        void SetGlowAmount(const f32 amount);

        /// @brief Returns how much of the text's glow and inner glow depends on the values
        f32 GetGlowAmount() const;

    //Called by the owning text
        /// @brief Copies the values shown now, averaged down when there are more than fit
        /// @return How many there are, 0 while the glyphs rest
        uSize readValues(std::array<f32, _MaxValueCount>* values) const;

    private:
        std::span<const f32> _values {};
        Vector4 _peakColor { 1.0f, 1.0f, 1.0f, 0.0f };
        f32
            _scaleAmount { 0.5f },
            _rotateAmount { 0.0f }, //in degrees
            _glowAmount { 0.0f };
        bool _isShown { true };
    };
}