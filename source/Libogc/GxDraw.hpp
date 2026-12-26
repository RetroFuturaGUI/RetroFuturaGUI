/* What the Libogc.cpp files draw with. Rectangles and glyphs through GX and the textures the glyphs lie in. GX keeps its
   state between draws, so every draw here sets all it needs itself
*/
#pragma once
#include "AlignedMemory.hpp"
#include "IncludeHelper.hpp"
#include "IRectangle.hpp"
#include "Matrix4.hpp"
#include "ShapeMesh.hpp"
#include "Vector2.hpp"
#include "Vector4.hpp"
#include <array>
#include <gccore.h>
#include <memory>
#include <span>
#include <vector>

namespace RetroFuturaGUI
{
    class GxDraw final
    {
    public:
        /// @brief A corner of a glyph's triangles, in the text's own space and on its page from 0 to 1
        struct GlyphVertex
        {
            f32
                _X { 0.0f },
                _Y { 0.0f },
                _U { 0.0f },
                _V { 0.0f };
        };

        /// @brief A rectangle's outline
        struct Outline
        {
            Vector4 _CornerRadii { 0.0f };
            CutCorners _CutCorners { CutCorners::None };
            f32 _BorderWidth { 0.0f }; //0: filled
        };

        struct Fill
        {
            FillType _Type { FillType::Solid };
            std::span<const Vector4> _Colors {};
            f32
                _Offset { 0.0f },
                _Degree { 0.0f };
        };

        /// @brief The widest and highest texture GX takes, in pixels
        static constexpr u32 _MaxTextureSide { 1024 };

    //Drawing
        /// @brief Draws a rectangle's background or border. The opacity of the OpacityScopes around it is applied here
        /// @param projection The projection's matrix, as OpenGL takes it
        /// @param placement From the rectangle's own space, in pixels around its middle, into the projection's
        static void DrawShape(const Matrix4& projection, const Matrix4& placement, const Vector2& size, const Outline& outline, const Fill& fill);

        /// @brief Draws triangles of glyphs in one color, seen through as the page's coverage says
        static void DrawGlyphs(const Matrix4& projection, const Matrix4& placement, const Vector4& color, const u32 texture, std::span<const GlyphVertex> vertices);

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

        /// @brief Frees what was kept for shapes and unused for a while. GX must have finished drawing
        static void EndFrame();

    //Textures of one byte per pixel
        /// @brief Creates an empty texture. Its sides are multiples of 8, up to _MaxTextureSide
        /// @return Its number, 0 when there is no memory left or a side doesn't fit
        static u32 CreateCoverageTexture(const u32 width, const u32 height, const bool isSmoothed);

        /// @brief Copies rows of pixels into a texture. Its first row has to stay free, as markChanged writes there
        static void WriteCoverageTexture(const u32 texture, const u32 x, const u32 y, const u32 width, const u32 height, std::span<const u8> pixels);

    private:
        struct Texture
        {
            GXTexObj _Object {};
            AlignedMemory _Texels { nullptr }; //in GX's blocks of 8 by 4 pixels
            bool _IsSmoothed { false };
            u32
                _Width { 0 },
                _Height { 0 },
                _ChangeCount { 0 };
        };

        /// @brief A gradient's colors in a row once around
        struct ColorRamp
        {
            GXTexObj _Object {};
            AlignedMemory _Texels { nullptr };
            std::vector<GXColor> _Colors {}; //what it's found by
            u32 _LastFrame { 0 };
        };

        /// @brief The part of the screen that is drawn, in pixels from the top left
        struct ScreenArea
        {
            u32
                _Left,
                _Top,
                _Width,
                _Height;
        };

        static constexpr u32
            _rampWidth { 256 },
            _rampHeight { 4 }, //a row of GX's blocks
            _rampSize { _rampWidth * _rampHeight * 4 },
            _keptFrameCount { 60 };

        static constexpr u32
            _blockWidth { 8 },
            _blockHeight { 4 },
            _blockSize { 32 }; //bytes, also what GX aligns textures to
        static constexpr uSize _verticesPerBatch { 65532 }; //GX_Begin counts in 16 bits. A multiple of 3

        static constexpr uSize _planesPerBox { 4 };
        static constexpr f32 _clipTolerance { 1e-3f }; //an edge at half a pixel mustn't round up for an error in its last digits
        static constexpr f32 _pixelMiddleShift { 1.0f / 12.0f }; //GX looks at a pixel 7/12 of its width in, instead of at its middle
        static inline const Vector2 _halfScreen { 320.0f, 240.0f }; //close enough to tell how large a pixel is

        static inline std::vector<Texture> _textures {}; //a texture's number is its index + 1
        static inline bool _areTexturesChanged { false };
        static inline std::vector<std::unique_ptr<ColorRamp>> _ramps {};
        static inline std::vector<GXColor> _drawnColors {}; //kept between draws to save the allocation
        static inline u32 _frame { 0 };
        static inline ScreenArea
            _screen {},
            _clip {};
        static inline f32 _pixelsPerLayoutPixel { 1.0f }; //across. Below 1 on a widescreen television, whose picture is squeezed
        static inline bool _isAllCut { false }; //GX takes no empty rectangle, so the draws themselves stop

        /// @brief Has GX draw only inside an area
        static void applyScissor(const ScreenArea& area);

        /// @brief Loads the projection and returns the other matrix the way GX splits them: a projection without a rotation or  an offset, and the rest
        /// @param pull How much closer to the eye it's drawn, in GX's depth from -1 to 0
        static void loadProjection(const Matrix4& projection, const Matrix4& placement, const f32 pull, Mtx modelView);

        /// @brief Returns how much the depth of a tilted rectangle changes from one pixel to the next, 0 when it lies flat
        static f32 getDepthPerPixel(const Matrix4& projection, const Matrix4& placement, const Vector2& size);

        /// @brief Smooths a page while the picture is squeezed, as whole columns of its glyphs would be missing otherwise
        static void setFilter(Texture& texture);

        /// @brief Loads both matrices
        static void place(const Matrix4& projection, const Matrix4& placement);

        /// @brief Whether a rectangle lies flat and unturned, where a layout pixel is a screen pixel. As in Quad.vs
        static bool isPixelAligned(const Matrix4& projection, const Matrix4& placement);

        /// @brief Moves a place to the nearest whole pixels. Only for a pixel-aligned placement
        static Vector2 snapToPixels(const Matrix4& placement, const Vector2& position);
        static bool isWhole(const f32 value);

        /// @brief Has the ramp's colors run over the shape with the fill's direction, angle and offset
        static void placeGradient(const Fill& fill, const ShapeMesh::Kind kind, const Vector2& middle, const Vector2& size);

        /// @brief Returns the ramp holding _drawnColors, made or rewritten now if there is none
        /// @return nullptr when there is no memory left
        static ColorRamp* findRamp();
        static void writeRamp(ColorRamp& ramp);

        /// @brief Has Dolphin notice new pixels. The console itself doesn't need it
        static void markChanged(Texture& texture);

        /// @brief Has GX read a texture from now on, with its latest pixels
        static void useTexture(GXTexObj& texture);

        /// @brief Sets the blending and depth every draw here shares
        static void setBlending();
        static u8 toByte(const f32 value);
        static GXColor toGxColor(const Vector4& color);
        static bool isSameColor(const GXColor& left, const GXColor& right);

        /// @brief Sets the color and the blending for what is drawn next
        /// @return false when it would be invisible
        static bool useColor(const Vector4& color);

        /// @brief The texture with the number, or nullptr
        static Texture* findTexture(const u32 texture);
    };
}