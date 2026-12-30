#pragma once
#include "IGlyphSource.hpp"
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>

namespace RetroFuturaGUI
{
    /// @brief Glyphs of a bitmap font baked by FontCartographer: a glyph table (<Name>.txt) and the pages it names beside it,
    ///        as .png or as .i4 (GameCube's and Wii's own texture data, GX_TF_I4). It has one size and doesn't shape, so
    ///        FontManager places its characters one by one. Sources drawing from the same table share what was read from it.
    class BitmapGlyphSource final : public IGlyphSource
    {
    public:
        /// @brief Opens a bitmap font by its glyph table. Read once: a table opened before isn't read from the file again.
        /// @return nullptr when the table or one of its pages is missing or damaged; the reason is printed.
        static std::unique_ptr<BitmapGlyphSource> Open(std::string_view path);

        /// @brief Returns whether a font file is a glyph table, by its extension.
        static bool IsGlyphTable(std::string_view path);

        /// @brief Returns the font's name as its table gives it, which it's found by like an installed font by its family.
        const std::string& GetName() const;

        bool SetPixelSize(const f32 pixels) override;
        f32 GetPixelSize() const override;
        std::vector<f32> GetPixelSizes() const override;
        FontMetrics GetMetrics() const override;
        GlyphFilter GetFilter() const override;
        bool HasColorGlyphs() const override;
        bool HasGlyph(const u32 codePoint) const override;
        bool RenderGlyph(const u32 codePoint, GlyphBitmap* bitmap) override;
        bool RenderGlyphOutline(const u32 codePoint, const f32 width, GlyphBitmap* bitmap) override;
        bool Shape(std::u32string_view text, const ShapeDirection direction, std::vector<ShapedGlyph>* glyphs) override;
        bool RenderGlyphIndex(const u32 glyphIndex, GlyphBitmap* bitmap) override;
        bool RenderGlyphIndexOutline(const u32 glyphIndex, const f32 width, GlyphBitmap* bitmap) override;

    private:
        /// @brief How the pages are stored.
        enum class PageFormat : u32
        {
            Png,
            I4
        };

        /// @brief One page of the font, unpacked to a byte of coverage per pixel.
        struct Page
        {
            std::string _FileName {};
            i32 _Width { 0 },
                _Height { 0 };
            std::vector<u8> _Pixels {};
        };

        /// @brief Where a glyph is on its page, and how it sits on the baseline.
        struct TableGlyph
        {
            i32 _Page { 0 },
                _X { 0 },
                _Y { 0 },
                _Width { 0 },
                _Height { 0 },
                _BearingX { 0 },
                _BearingY { 0 },
                _Advance { 0 };
        };

        /// @brief What a glyph table and its pages hold.
        struct GlyphTable
        {
            std::string _Name {};
            i32 _Size { 0 };
            FontMetrics _Metrics {};
            PageFormat _Format { PageFormat::Png };
            std::vector<Page> _Pages {};
            std::unordered_map<u32, TableGlyph> _Glyphs {}; //by code point
        };

        explicit BitmapGlyphSource(std::shared_ptr<const GlyphTable> table);

        /// @brief Reads a table and its pages.
        /// @return why it can't be used, empty when it can.
        static std::string readTable(std::string_view path, GlyphTable& table);

        /// @brief Reads one line above the glyphs ("Size 16"). A line of a name it doesn't know is skipped.
        /// @return false when the line is damaged.
        static bool readHeaderLine(std::string_view name, std::string_view value, GlyphTable& table);

        /// @brief Reads one glyph's line and checks that the glyph lies on its page.
        /// @return false when the line is damaged.
        static bool readGlyphLine(std::string_view line, GlyphTable& table);

        /// @brief Unpacks a page's file into its pixels.
        /// @return false when the file isn't a page of the size the table names.
        static bool unpackPage(const std::vector<u8>& file, const PageFormat format, Page& page);

        /// @brief Unpacks GX_TF_I4: tiles of 8 x 8 pixels, row by row, two pixels in a byte with the left one in the high bits.
        static bool unpackI4(const std::vector<u8>& file, Page& page);
        static bool unpackPng(const std::vector<u8>& file, Page& page);

        /// @brief Reads a whole file.
        /// @return false when it can't be read, is empty or is bigger than any font's.
        static bool readFile(const std::filesystem::path& path, std::vector<u8>& bytes);

        /// @brief Takes the next line off the text, without its line break.
        static std::string_view takeLine(std::string_view& text);

        /// @brief Takes the next number off the text, with the spaces before it.
        /// @return false when the text doesn't start with a whole number.
        static bool takeNumber(std::string_view& text, i32& number);

        /// @brief Draws the hollow box standing for a character the font lacks, as other fonts bring one.
        void renderMissingGlyph(GlyphBitmap& bitmap) const;

        std::shared_ptr<const GlyphTable> _table { nullptr };
        static inline std::unordered_map<std::string, std::shared_ptr<const GlyphTable>> _sharedTables {}; //by path, kept until the program ends
        static constexpr i32
            _maxSize { 512 }, //FontCartographer's biggest font size
            _maxSide { 8192 }; //of a page, and the farthest a glyph may reach
        static constexpr uSize _tileSide { 8 };
        static constexpr std::uintmax_t _maxFileBytes { 64ull << 20 };
    };
}
