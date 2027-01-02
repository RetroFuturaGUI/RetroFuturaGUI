/* What the Libogc.cpp files draw with: rectangles and glyphs through GX. GX keeps its state between draws, so every draw here
   sets all it needs itself
*/
#pragma once
#include "GxFade.hpp"
#include "GxFill.hpp"
#include "GxGaps.hpp"
#include "GxGeometry.hpp"
#include "IncludeHelper.hpp"
#include "IRectangle.hpp"
#include "Matrix4.hpp"
#include "ShapeMesh.hpp"
#include "Vector2.hpp"
#include "Vector4.hpp"
#include <array>
#include <gccore.h>
#include <span>
#include <vector>

namespace RetroFuturaGUI
{
    class GxDraw final
    {
    public:
        static constexpr u8 _GeometryFormat { GX_VTXFMT2 }; //the vertex format Roux has Polygonomicon write into a mesh's draw commands

        /// @brief A corner of a glyph's triangles, in the text's own space
        struct GlyphVertex
        {
            Vector2
                _Position { 0.0f },
                _PagePlace { 0.0f }, //from 0 to 1
                _MaskPosition { 0.0f }; //where the mask is laid by, when GlyphArea says so
            f32
                _Blend { 0.0f }, //how far it blends toward the pulse's peak color
                _Brightness { 1.0f }; //what the pulse leaves of its alpha
        };

        /// @brief A corner of a triangle whose color runs from corner to corner
        struct ColorVertex
        {
            Vector2 _Position { 0.0f };
            Vector4 _Color { 1.0f };
        };

        /// @brief What a text's fill runs over, in the text's own space
        struct GlyphArea
        {
            Vector2
                _Size { 1.0f },
                _Middle { 0.0f };
            bool
                _HasMaskPlaces { false }, //a mask for each line, by _MaskPosition around the middle
                _AreGlyphsMoved { false }; //turned, scaled or moved each on its own, off the screen's pixels
        };

        /// @brief A text's layers lie closer than the depth tells apart, so they draw without writing it and it follows alone
        enum class GlyphPass : u32
        {
            Color,
            Depth,
            ColorAndDepth //for a text of one layer
        };

        /// @brief A rectangle's outline
        struct Outline
        {
            Vector4 _CornerRadii { 0.0f };
            CutCorners _CutCorners { CutCorners::None };
            f32 _BorderWidth { 0.0f }; //0: filled
            GxFade _Fade {}; //draws its shadow or glow in place of the shape itself
            GxGaps _Gaps {};
        };

    //Drawing
        /// @brief Draws a rectangle's background or border or a shadow or glow of it. The opacity of the OpacityScopes around it is applied here
        /// @param projection The projection's matrix, as OpenGL takes it
        /// @param placement From the rectangle's own space, in pixels around its middle, into the projection's
        static void DrawShape(const Matrix4& projection, const Matrix4& placement, const Vector2& size, const Outline& outline, const GxFill& fill);

        /// @brief Draws triangles of glyphs with a fill, seen through as the page's coverage says
        /// @param texture The page's number in GxTextures
        static void DrawGlyphs(const Matrix4& projection, const Matrix4& placement, const GlyphArea& area, const GxFill& fill, const u32 texture, std::span<const GlyphVertex> vertices, const GlyphPass pass);

        /// @brief Draws triangles with a color of their own in each corner. The opacity of the OpacityScopes around it is applied here.
        /// @param brightness From 0 for black to 1 for the colors as they are.
        static void DrawColorTriangles(const Matrix4& projection, const Matrix4& placement, std::span<const ColorVertex> vertices, const f32 brightness);

        /// @brief Draws a model's mesh. The opacity of the OpacityScopes around it is applied here
        /// @param placement From the model file's units into the projection's
        /// @param texture Its picture's number in GxTextures, 0 for none
        /// @param color What the picture is multiplied by, or the mesh is painted in without one
        static void DrawGeometry(const Matrix4& projection, const Matrix4& placement, const GxGeometry& geometry, const u32 texture, const Vector4& color);

        /// @brief Has GX draw into the whole picture, with a layout pixel's middle where GX looks at a pixel
        /// @param layoutWidth How wide the layout is. Wider than the picture for a widescreen television, which stretches it
        static void SetViewport(const u32 width, const u32 height, const u32 layoutWidth);

        /// @brief Cuts everything drawn from now on to rectangles on the screen. A tilted one cuts at the upright box around it,
        ///        as GX cuts along whole rows and columns only
        /// @param planes Four per rectangle, each through the eye and an edge, in order around it. None: the whole screen
        /// @param projection The projection whose eye the planes run through
        static void SetClip(std::span<const Vector4> planes, const Matrix4& projection);

        /// @brief Sets the whole screen's depth back to the farthest and leaves the colors
        static void ClearDepth();

        /// @brief Has everything drawn from now on hide behind what is nearer or cover it. Returns what was set before
        static bool EnableDepthTest(const bool enable);

        /// @brief Frees what was kept for shapes and unused for a while. GX must have finished drawing
        static void EndFrame();

    private:
        /// @brief The part of the screen that is drawn, in pixels from the top left
        struct ScreenArea
        {
            u32
                _Left,
                _Top,
                _Width,
                _Height;
        };

        static constexpr uSize _verticesPerBatch { 65532 }; //GX_Begin counts in 16 bits. A multiple of 3

        static constexpr uSize _planesPerBox { 4 };
        static constexpr f32 _clipTolerance { 1e-3f }; //an edge at half a pixel mustn't round up for an error in its last digits
        static constexpr f32 _pixelMiddleShift { 1.0f / 12.0f }; //GX looks at a pixel 7/12 of its width in, instead of at its middle
        static inline const Vector2 _halfScreen { 320.0f, 240.0f }; //close enough to tell how large a pixel is

        static constexpr f32 _longestGradientEdge { 10.0f }; //pixels

        static inline std::vector<GXColor> _drawnColors {}; //kept between draws to save the allocations
        static inline std::vector<GlyphVertex> _splitVertices {};
        static inline ScreenArea
            _screen {},
            _clip {};
        static inline f32 _pixelsPerLayoutPixel { 1.0f }; //across. Below 1 on a widescreen television, whose picture is squeezed
        static inline bool _isAllCut { false }; //GX takes no empty rectangle, so the draws themselves stop
        static inline bool _isDepthTested { true };

        /// @brief Has GX draw only inside an area
        static void applyScissor(const ScreenArea& area);

        /// @brief Loads the projection and returns the other matrix the way GX splits them: a projection without a rotation or  an offset, and the rest
        /// @param pull How much closer to the eye it's drawn, in GX's depth from -1 to 0
        static void loadProjection(const Matrix4& projection, const Matrix4& placement, const f32 pull, Mtx modelView);

        /// @brief Returns how much the depth of a tilted rectangle changes from one pixel to the next, 0 when it lies flat
        static f32 getDepthPerPixel(const Matrix4& projection, const Matrix4& placement, const Vector2& size);

        /// @brief Loads both matrices
        static void place(const Matrix4& projection, const Matrix4& placement);

        /// @brief Whether a rectangle lies flat and unturned, where a layout pixel is a screen pixel. As in Quad.vs
        static bool isPixelAligned(const Matrix4& projection, const Matrix4& placement);

        /// @brief Whether something faces the screen and is shown at its own size through a perspective too
        static bool isShownUnscaled(const Matrix4& projection, const Matrix4& placement);

        /// @brief Moves a place to the nearest whole pixels. Only for a pixel-aligned placement
        static Vector2 snapToPixels(const Matrix4& placement, const Vector2& position);
        static bool isWhole(const f32 value);

        /// @brief Has the ramp's colors run over the shape with the fill's direction, angle and offset
        static void placeGradient(const GxFill& fill, const ShapeMesh::Kind kind, const Vector2& middle, const Vector2& size);

        /// @brief Loads the matrix that leads from vertices to pixels around the middle of the fill
        static void loadPosition(const u32 matrix, const Vector2& offset);

        /// @brief Splits triangles until none is long, into _splitVertices. GX runs a gradient straight between corners, so one
        ///        around the middle needs them close together
        static void splitTriangles(std::span<const GlyphVertex> vertices);

        /// @brief Returns where a triangle's corners lie along a radial or conic gradient
        static std::array<f32, 3> getGradientPlaces(std::span<const GlyphVertex> triangle, const FillType type, const GlyphArea& area);

        /// @brief Sets the blending and depth every draw here shares
        static void setBlending();

        /// @brief Sets how depth is tested and whether it is written. Neither happens while the test is off
        static void setDepth(const u8 comparison, const bool isWritten);
        static u8 toByte(const f32 value);
        static GXColor toGxColor(const Vector4& color);
    };
}