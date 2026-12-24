/* What the Libogc.cpp files draw with: colored quads and glyphs through GX, and the textures the glyphs lie in. GX keeps its
   state between draws, so every draw here sets all it needs itself.
*/
#pragma once
#include "IncludeHelper.hpp"
#include "Matrix4.hpp"
#include "Vector4.hpp"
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

        /// @brief The widest and highest texture GX takes, in pixels
        static constexpr u32 _MaxTextureSide { 1024 };

    //Drawing
        /// @brief Draws a rectangle of one color, 1 wide and high around its middle before the placement
        /// @param projection The projection's matrix, as OpenGL takes it
        /// @param placement From the rectangle's own space into the projection's
        /// @param color The opacity of the OpacityScopes around it is applied here
        static void DrawRectangle(const Matrix4& projection, const Matrix4& placement, const Vector4& color);

        /// @brief Draws triangles of glyphs in one color, seen through as the page's coverage says
        static void DrawGlyphs(const Matrix4& projection, const Matrix4& placement, const Vector4& color, const u32 texture, std::span<const GlyphVertex> vertices);

        /// @brief Sets the whole screen's depth back to the farthest and leaves the colors
        static void ClearDepth();

    //Textures of one byte per pixel
        /// @brief Creates an empty texture. Its sides are multiples of 8, up to _MaxTextureSide
        /// @return Its number, 0 when there is no memory left or a side doesn't fit
        static u32 CreateCoverageTexture(const u32 width, const u32 height, const bool isSmoothed);

        /// @brief Copies rows of pixels into a texture
        static void WriteCoverageTexture(const u32 texture, const u32 x, const u32 y, const u32 width, const u32 height, std::span<const u8> pixels);

    private:
        /// @brief Frees what memalign gave
        struct TexelDeleter
        {
            void operator()(u8* texels) const;
        };

        struct Texture
        {
            GXTexObj _Object {};
            std::unique_ptr<u8, TexelDeleter> _Texels { nullptr }; //in GX's blocks of 8 by 4 pixels
            u32
                _Width { 0 },
                _Height { 0 };
        };

        static constexpr u32
            _blockWidth { 8 },
            _blockHeight { 4 },
            _blockSize { 32 }; //bytes, also what GX aligns textures to
        static constexpr uSize _verticesPerBatch { 65532 }; //GX_Begin counts in 16 bits. A multiple of 3

        static inline std::vector<Texture> _textures {}; //a texture's number is its index + 1
        static inline bool _areTexturesChanged { false };

        /// @brief Loads the two matrices the way GX splits them: a projection without a rotation or an offset, and the rest
        static void place(const Matrix4& projection, const Matrix4& placement);

        /// @brief Draws the rectangle 1 wide and high around its middle, untextured, with the color set
        static void drawQuad();

        /// @brief Sets the color and the blending for what is drawn next
        /// @return false when it would be invisible
        static bool useColor(const Vector4& color);

        /// @brief The texture with the number, or nullptr
        static Texture* findTexture(const u32 texture);
    };
}
