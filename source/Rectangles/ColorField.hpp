#pragma once
#include "IRectangle.hpp"
#include "Vector3.hpp"
#if defined(RFG_RENDERER_LIBOGC)
#include "GxDraw.hpp"
#include <vector>
#endif

namespace RetroFuturaGUI
{
    /// @brief The ColorPicker's field of colors: every hue, from white to fully saturated, as a circle or a square. It
    ///        computes its colors, so it takes none, and no features that would change the colors it shows.
    class ColorField final : public IRectangle
    {
    public:
        /// @brief Constructs a ColorField that draws using the given projection. It starts as a circle.
        ColorField(Projection* projection);

        /// @brief Draws the field.
        void Draw() override;

        /// @brief Sets whether the field is a circle or a square.
        void SetShape(const ColorFieldShape shape);

        /// @brief Sets how bright the field is drawn, 0..1.
        void SetBrightness(const f32 brightness);

        /// @brief The fully saturated color of a hue, from red at 0 through green and blue back to red at 1. ColorField.fs has the same formula
        static Vector3 GetHueColor(const f32 hue);

    private:
        ColorFieldShape _shape { ColorFieldShape::Circle };
        f32 _brightness { 1.0f };

#if defined(RFG_RENDERER_LIBOGC)
        /// @brief The color at a hue and saturation at full brightness
        static Vector4 getColor(const f32 hue, const f32 saturation);

        /// @brief Adds two triangles between four corners given in order around them
        void addQuad(const GxDraw::ColorVertex& first, const GxDraw::ColorVertex& second, const GxDraw::ColorVertex& third, const GxDraw::ColorVertex& fourth);
        void addCircle();
        void addSquare();

        static constexpr uSize _hueStepCount { 72 }; //a multiple of 6. Between those six hues the colors change evenly
        std::vector<GxDraw::ColorVertex> _vertices {};
#endif
    };
}