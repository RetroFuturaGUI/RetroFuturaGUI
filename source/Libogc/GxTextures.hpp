/* The textures GX reads by number like OpenGL does. Glyph pages, pictures and the small tiles patterns are made of. GX reads
   them in blocks from the main memory, so each keeps its pixels there, or points at a picture built into the program
*/
#pragma once
#include "AlignedMemory.hpp"
#include "AssetFiles.hpp"
#include "IncludeHelper.hpp"
#include "IntVector2.hpp"
#include <gccore.h>
#include <memory>
#include <span>
#include <vector>

namespace RetroFuturaGUI
{
    class GxTextures final
    {
    public:
        /// @brief The widest and highest texture GX takes (pixels)
        static constexpr u32 _MaxSide { 1024 };

    //Glyph pages
        /// @brief Creates an empty page. Its sides are multiples of 8, up to _MaxSide
        /// @return Its number, 0 when there is no memory left or a side doesn't fit
        static u32 CreateCoverage(const u32 width, const u32 height, const bool isSmoothed);

        /// @brief Copies rows of pixels into a page. Its first row has to stay free, as markChanged writes there
        static void WriteCoverage(const u32 texture, const u32 x, const u32 y, const u32 width, const u32 height, std::span<const u8> pixels);

        /// @brief Smooths every page while the picture is squeezed, as whole columns of its glyphs would be missing otherwise
        static void SetPictureSqueezed(const bool isSqueezed);

    //Pictures
        /// @brief Shows a picture Roux or tools/icon_masks converted, header included, from where it lies. The bytes must outlive the texture
        /// @return Its number, 0 when it isn't one
        static u32 CreateConverted(std::span<const u8> file);

        /// @brief Shows a converted picture and keeps its memory as long as the texture
        static u32 CreateConverted(LoadedFile&& file);

        /// @brief Whether the bytes are a picture Roux converted
        static bool IsConverted(std::span<const u8> file);

        /// @brief Returns the size of a picture Roux converted, before it was scaled down for the console
        static IntVector2 GetConvertedSize(std::span<const u8> file);

        /// @brief Converts RGBA pixels, bottom row first as OpenGL takes them, no side above _MaxSide
        /// @param shownSize The picture's own size, before it was scaled down to fit
        static u32 CreatePicture(std::span<const u8> pixels, const IntVector2& size, const IntVector2& shownSize);

    //Tiles
        /// @brief Creates a texture from a byte per pixel, top row first, and with alphas one more for them. Sides are multiples of 8
        static u32 CreateTile(const u32 width, const u32 height, std::span<const u8> grays, std::span<const u8> alphas, const bool isSmoothed);

    //Every texture
        /// @brief Forgets a texture. GX may still draw from it, so its memory is freed at EndFrame. 0 is ignored
        static void Delete(const u32 texture);

        /// @brief Frees memory GX may still draw from at EndFrame, such as a model's. Only the thread that draws may call it
        static void DeleteAfterFrame(AlignedMemory&& memory);

        /// @brief Returns the size, for a picture its own before it was scaled down. 0 x 0 for a number without a texture
        static IntVector2 GetSize(const u32 texture);

        /// @brief Whether its alpha means something. A gray picture's reads as its gray, though it's opaque
        static bool HasAlpha(const u32 texture);

        /// @brief Whether no pixel of it is see-through
        static bool IsOpaque(const u32 texture);

        /// @brief Whether GX can repeat it, for which both sides must be powers of two
        static bool IsRepeatable(const u32 texture);

        /// @brief Has GX read a texture from one of its 8 maps
        /// @param isSmoothed Smooths a page that otherwise shows hard pixels. Pictures and tiles keep what they were created with
        /// @return false when there is no such texture
        static bool Use(const u32 texture, const u8 map, const bool isRepeated, const bool isSmoothed);

        /// @brief Has GX read colors in a row from a map, evenly spread and the last one running back into the first
        /// @return false when there is no memory left
        static bool UseRamp(std::span<const GXColor> colors, const u8 map);

        /// @brief Frees what was deleted, and ramps unused for a while. GX must have finished drawing
        static void EndFrame();

        static bool IsSameColor(const GXColor& left, const GXColor& right);

    private:
        struct Texture
        {
            GXTexObj _Object {};
            AlignedMemory _Texels { nullptr }; //empty for a picture lying in the program
            u32
                _Format { GX_TF_I8 },
                _Width { 0 }, //0: the number is free
                _Height { 0 },
                _CopyCount { 0 }, //smaller copies following it, each half as large as the one before. Shown farther away
                _ChangeCount { 0 };
            IntVector2 _ShownSize { 0 };
            bool
                _IsPage { false },
                _IsSmoothed { true };
        };

        /// @brief A gradient's colors in a row once around
        struct ColorRamp
        {
            GXTexObj _Object {};
            AlignedMemory _Texels { nullptr };
            std::vector<GXColor> _Colors {}; //what it's found by
            u32 _LastFrame { 0 };
        };

        static constexpr u32
            _blockSize { 32 }, //bytes, also what GX aligns textures to
            _pageBlockWidth { 8 },
            _pageBlockHeight { 4 },
            _rampWidth { 256 },
            _rampHeight { 4 }, //a row of GX's blocks
            _rampSize { _rampWidth * _rampHeight * 4 },
            _keptFrameCount { 60 };

        //The header of a picture Roux converted (Roux/packages/core/src/pictures/GxTexture.ts). tools/icon_masks writes it too.
        static constexpr uSize
            _headerSize { 32 },
            _widthOffset { 4 },
            _heightOffset { 6 },
            _copyCountOffset { 8 },
            _formatOffset { 9 }, //3 bytes
            _shownWidthOffset { 12 },
            _shownHeightOffset { 14 };

        static inline std::vector<Texture> _textures {}; //a texture's number is its index + 1
        static inline std::vector<AlignedMemory> _deleted {};
        static inline std::vector<std::unique_ptr<ColorRamp>> _ramps {};
        static inline bool
            _areTexturesChanged { false },
            _isPictureSqueezed { false };
        static inline u32 _frame { 0 };

        static u32 add(Texture&& texture, const u8* texels);

        /// @brief The bytes a texture takes in whole blocks, 0 for a format not used here
        static uSize getByteCount(const u32 format, const u32 width, const u32 height);
        static AlignedMemory allocate(const uSize byteCount);

        /// @brief The texture with the number, or nullptr
        static Texture* find(const u32 texture);
        static void setPageFilter(Texture& texture, const bool isSmoothed);
        static void load(GXTexObj& texture, const u8 map);

        /// @brief Has Dolphin notice new pixels. The console itself doesn't need it
        static void markChanged(Texture& texture);

        /// @brief The ramp of the colors, made or rewritten now if there is none
        static ColorRamp* findRamp(std::span<const GXColor> colors);
        static void writeRamp(ColorRamp& ramp, std::span<const GXColor> colors);
        static u16 readU16(std::span<const u8> file, const uSize offset);

        /// @brief The nearest color without alpha in 16 bits, red 5, green 6, blue 5
        static u16 toRgb565(const u8* pixel);

        /// @brief The nearest color in 16 bits. Opaque with 5 bits each, or 3 for the alpha and 4 for each color
        static u16 toRgb5a3(const u8* pixel);
    };
}