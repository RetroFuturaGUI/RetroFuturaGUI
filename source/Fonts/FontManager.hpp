#pragma once
#include "IncludeHelper.hpp"
#include "IGlyphSource.hpp"
#include <unordered_map>
#include <unordered_set>
#include <span>
#include <map>
#include <memory>
#include <list>
#include <string>
#include <vector>
#include "UnicodeBlocks.hpp"
#include "Fonts.hpp"

struct FT_LibraryRec_; //FreeType's library. Only FontManagerShared.cpp needs its headers.

namespace RetroFuturaGUI
{
    /// @brief The unit a font size is given in
    enum class FontSizeUnit : u32
    {
        Pixels,
        Points
    };

    struct Glyph
    {
        f32 _UV[4] { 0.0f, 0.0f, 0.0f, 0.0f }; // minU, minV, maxU, maxV
        i32
            _Size[2] { 0, 0 },
            _Bearing[2] { 0, 0 };
        u32 
            _Advance { 0 },
            _CodePoint { 0 },
            _OriginX { 0 },
            _OriginY { 0 },
            _EndX { 0 },
            _EndY { 0 },
            _BearingX { 0 },
            _BearingY { 0 },
            _TextureID { 0 }; // the page holding the glyph
        bool _IsColor { false }; // on a color page, drawn in its own colors instead of the fill
    };

    /// @brief One row of glyphs of about the same height on a glyph page
    struct GlyphShelf
    {
        u32 _Y { 0 }, // its top on the page
            _Height { 0 },
            _PenX { 0 }; // where its next glyph goes
    };

    /// @brief One texture of rendered glyphs, shared by every font and size, filled shelf by shelf. Gray glyphs (one byte per
    ///        pixel), color glyphs (four) and bitmap fonts' glyphs (one, drawn unsmoothed) have pages of their own.
    struct GlyphPage
    {
        u32 _TextureID { 0 },
            _Side { 0 }, // width and height
            _NextShelfY { 0 }; // where its next shelf starts
        std::vector<GlyphShelf> _Shelves {};
    };

    struct GlyphBlock
    {
        u32 _CodePointFirst { 0 },
            _CodePointLast { 0 };
        std::unordered_map<u32, Glyph> _Glyphs; // of a source that can't shape, keyed by codepoint; a glyph keeps its address when others are added
        std::unordered_map<u64, Glyph> _OutlineGlyphs; // glyphs widened for text outlines, keyed by the width (FontSizeToKey) above the codepoint
        std::unordered_map<u32, Glyph> _IndexGlyphs; // glyphs found by shaping, keyed by their index in the source
        std::unordered_map<u64, Glyph> _IndexOutlineGlyphs; // those widened for text outlines, keyed by the width above the index
        std::unordered_map<u64, Glyph> _ShadowGlyphs; // blurred for drop shadows, keyed by shadowGlyphKey
        std::unordered_map<u64, Glyph> _InnerGlowGlyphs; // lit inside for inner glows, keyed by innerGlowGlyphKey
        std::string _FontFile {}; // the font file and face the source draws from: neighboring blocks of one file are shaped together
        std::unique_ptr<IGlyphSource> _Source { nullptr }; // kept until the program ends, for glyphs rendered on first use and for outlines
        f32 _Scale { 1.0f }; // the font's size over the source's, for a source extending a font from a fixed size it offers
    };

    struct GlyphAtlas
    {
        f32 _FontSize { 16.0f }; // the size the glyphs were rendered at, in pixels
        FontMetrics _Metrics {}; // of the font itself, not of the fonts extending it
        std::unordered_map<u32, GlyphBlock> _GlyphBlocks; // keyed by first codepoint; a bitmap font's one block for all its characters by _wholeFontKey
        std::list<GlyphBlock> _FallbackBlocks {}; // fonts outside the fontset drawing what it lacks: the default font, opened when first needed
        std::unordered_map<u32, GlyphBlock*> _FallbackFor {}; // the block drawing a character its own block's font lacks, nullptr for none; found once
        std::unordered_set<u32> _CharsetBlocksTried {}; // the character sets' blocks it tried to add, by first code point, each tried once
        std::unordered_map<u32, GlyphBlock> _CharsetFallbackBlocks {}; // the character sets' fonts drawing what the font's own blocks lack, keyed by first codepoint. One without a source couldn't be opened
        std::unordered_map<std::string, GlyphBlock> _SystemFallbackBlocks {}; // the system's fallback fonts (Android's CJK and emoji) drawing what no other font has, by file and face. One without a source couldn't be opened
        bool _IsDefaultFontLookedFor { false };
    };

    struct FontInfo
    {
        std::string _Family {}; // the family it was asked for and is found by; a family that isn't installed shows another font under this name
        PlatformBridge::Fonts::Slant _Slant { PlatformBridge::Fonts::Slant::Roman }; // the style asked for, found by like the family
        PlatformBridge::Fonts::Weight _Weight { PlatformBridge::Fonts::Weight::Normal };
        PlatformBridge::Fonts::FontProperty _FontProperty {}; // the font file shown
        std::unordered_map<u32, GlyphAtlas> _Atlasses; // keyed by FontSizeToKey
    };

    /// @brief One glyph of a shaped text: the block drawing it, which glyph, the character it starts at and how it moves the pen.
    struct PlacedGlyph
    {
        GlyphBlock* _Block { nullptr }; // nullptr when no block of the font covers the character: nothing is drawn
        u32 _GlyphIndex { 0 }, // the glyph in the block's source, when shaped
            _CodePoint { 0 }, // the character, when placed by itself because its source can't shape
            _Cluster { 0 }; // the first character it draws, counted in the text shaped
        Vector2
            _Advance { 0.0f }, // pixels at the font's size, y up; when shaped
            _Offset { 0.0f }; // from the pen to the glyph's origin
        bool _IsShaped { false },
            _IsRightToLeft { false }; // shaped right to left: the character's start is the glyph's right edge
        f32 _Spacing { 0.0f }; // pixels added after it along the line. The text's letter spacing, when the next glyph starts another cluster
    };

    class FontManager
    {
    private:
        enum LoadFontResult : i32
        {
            Success = 0,
            FontAlreadyLoaded = 1,
            FreeTypeError = 2,
            FontNotFound = 3
        };

    public:
        /// @brief Initializes the FontManager and the underlying FreeType library, where the build has it.
        /// @return 0 on success, or a non-zero FreeType error code.
        static i32 Init();

        /// @brief Adds a font from a file of the app's own, found by its name from then on like an installed font by its
        ///        family, and before an installed one of that name. So far that's a bitmap font baked by FontCartographer,
        ///        given by its glyph table (<Name>.txt). Add it before a text names it: a font shown already keeps its look.
        ///        A bitmap font has one style and one size (GetOfferedSizes) and is scaled to any other. It loads whole, so
        ///        its blocks needn't be asked for. A file of a name added before takes its place.
        /// @return false when the file isn't one, or is damaged; the reason is printed.
        static bool AddFontFile(std::string_view path);

        /// @brief Loads a font face for the given family, size and style, for the given codepoint range. No glyph is rendered
        ///        yet: each one is rendered when it's first shown
        ///        A family that isn't installed shows the default font instead, or else the first font loaded, kept under the
        ///        name asked for. A style the family lacks shows its closest one.
        /// @param extendMode If true, glyphs are added to an already-loaded font instead of failing with FontAlreadyLoaded.
        /// @return A LoadFontResult describing the outcome.
        static LoadFontResult LoadFont(std::string_view fontFamily, const f32 size, const FontSizeUnit sizeUnit, const PlatformBridge::Fonts::Slant slant, const PlatformBridge::Fonts::Weight weight, const u32 codePointFirst, const u32 codePointLast, const bool extendMode = false);

        /// @brief Returns all currently loaded fonts.
        /// @return A constant reference to the list of loaded FontInfo entries.
        static const std::list<FontInfo>& GetFonts();

        /// @brief Finds the loaded FontInfo matching the given family, size and style, loading its Basic Latin glyphs when it isn't loaded yet.
        /// @return A pointer to the matching FontInfo, or nullptr if it couldn't be loaded.
        static const FontInfo* GetFontInfo(std::string_view fontFamily, const f32 size, const FontSizeUnit sizeUnit, const PlatformBridge::Fonts::Slant slant, const PlatformBridge::Fonts::Weight weight);

        /// @brief Returns the family shown in place of one that isn't installed. The default font (SetDefaultFont), else the first font loaded, else Arial (DejaVu Sans on Linux, Roboto on Android)
        static std::string GetDefaultFontFamily();

        /// @brief Sets the font shown in place of a family that isn't installed, loading it.
        static void SetDefaultFont(std::string_view fontFamily, const f32 size, const FontSizeUnit sizeUnit, const PlatformBridge::Fonts::Slant slant = PlatformBridge::Fonts::Slant::Roman, const PlatformBridge::Fonts::Weight weight = PlatformBridge::Fonts::Weight::Normal, const u32 codePointFirst = BasicLatinFirst, const u32 codePointLast = BasicLatinLast);

        /// @brief Returns the sizes a font offers in the given unit, smallest first: a bitmap font's fixed sizes. Empty for a
        ///        font shown at any size, and for one that can't be opened.
        static std::vector<f32> GetOfferedSizes(std::string_view fontFamily, const PlatformBridge::Fonts::Slant slant, const PlatformBridge::Fonts::Weight weight, const FontSizeUnit sizeUnit);

        /// @brief Converts a font size to pixels.
        static constexpr f32 ToPixels(const f32 size, const FontSizeUnit sizeUnit)
        {
            return FontSizeUnit::Points == sizeUnit ? size * _pixelsPerInch / _pointsPerInch : size;
        }

        /// @brief Converts a size in pixels to the given unit.
        static constexpr f32 FromPixels(const f32 pixels, const FontSizeUnit sizeUnit)
        {
            return FontSizeUnit::Points == sizeUnit ? pixels * _pointsPerInch / _pixelsPerInch : pixels;
        }

        /// @brief Converts a size in pixels to the key a font's atlasses are found by: 1/64 pixels, so fractional sizes stay apart.
        static u32 FontSizeToKey(const f32 pixels);

        /// @brief Looks up the glyph for the given codepoint within a glyph atlas, among the glyphs made so far.
        /// @return A pointer to the Glyph, or nullptr if the codepoint is not present in the atlas.
        static const Glyph* GetGlyph(const GlyphAtlas& atlas, const u32 codePoint);

        /// @brief Finds the glyph drawing a codepoint in the font at a size (FontSizeToKey). A glyph not shown before is
        ///        rendered now, through the upload context when no GL context is current. Call
        ///        FlushGlyphUploads once the text is laid out.
        /// @return nullptr when no block of the font covers the code point, or no context is there to render it with.
        static const Glyph* FindGlyph(const FontInfo& font, const u32 sizeKey, const u32 codePoint);

        /// @brief Whether the font or one of its fallback fonts has the character
        static bool HasCharacter(const FontInfo& font, const u32 sizeKey, const u32 codePoint);

        /// @brief Lets the other windows' contexts see the glyphs rendered since the last call: textures are shared between
        ///        contexts, but another one sees a change only once it's flushed. Does nothing when nothing was rendered.
        static void FlushGlyphUploads();

        /// @brief Finds a glyph widened by width pixels for a text outline, rendering it into the block's pages the first time,
        ///        through the upload context when no GL context is current.
        /// @return nullptr when no block of the font covers the code point, or no context is there to render it with. A glyph
        ///        without an outline to widen (a bitmap font's) gives an empty glyph.
        static const Glyph* FindGlyphOutline(const FontInfo& font, const u32 sizeKey, const u32 codePoint, const f32 width);

        /// @brief Shapes a run of text of one direction with the font at a size (FontSizeToKey), one run per glyph source: the
        ///        characters each block covers go to its font together, and joiners, variation selectors, skin tones and
        ///        combining marks stay with the run before them, so an emoji sequence reaches the emoji font whole. A character
        ///        its block's font lacks is drawn by another font of the fontset that has it, else by the default font. A
        ///        source that can't shape places its characters one by one, unshaped. Right to left, the glyphs come out in the
        ///        order they're drawn, from the left.
        static void ShapeText(const FontInfo& font, const u32 sizeKey, std::u32string_view text, const ShapeDirection direction, std::vector<PlacedGlyph>* glyphs);

        /// @brief Finds the glyph a placed glyph draws, rendering it the first time as FindGlyph does.
        /// @return nullptr when nothing covers it, or no context is there to render it with.
        static const Glyph* FindPlacedGlyph(const PlacedGlyph& placed);

        /// @brief Finds the glyph a placed glyph draws widened for a text outline, as FindGlyphOutline does.
        static const Glyph* FindPlacedGlyphOutline(const PlacedGlyph& placed, const f32 width);

        /// @brief Finds the glyph a placed glyph casts as a drop shadow: its coverage (a color glyph's alpha), widened by the
        ///        outline width when the text has an outline, and blurred so its edges fade over blur pixels. Rendered into the
        ///        block's pages the first time, once per blur and outline width, which are kept to 1/16 px below 4096 px.
        /// @return nullptr when nothing covers it, or no context is there to render it with.
        static const Glyph* FindPlacedGlyphShadow(const PlacedGlyph& placed, const f32 blur, const f32 outlineWidth);

        /// @brief Finds the glyph a placed glyph draws as an inner glow. Its coverage (a color glyph's alpha), full at its
        ///        edges and fading inward over width pixels, the edges measured from moved by offset (pixels, y up). Rendered
        ///        into the block's pages the first time, once per width (1/16 px below 512 px) and offset (whole pixels within 255).
        /// @return nullptr when nothing covers it, or no context is there to render it with
        static const Glyph* FindPlacedGlyphInnerGlow(const PlacedGlyph& placed, const f32 width, const Vector2& offset);

        /// @brief Extends an already-loaded fontset by loading glyphs for the given codepoint range from a fallback font family.
        static void ExtendFontset(std::string_view fontFamily, std::string_view fontFamilyExtension, const f32 size, const FontSizeUnit sizeUnit, const PlatformBridge::Fonts::Slant slant, const PlatformBridge::Fonts::Weight weight, const u32 codePointFirst, const u32 codePointLast);

        /// @brief Adds a character set. The Unicode blocks a script needs, each named by a code point inside it (HiraganaFirst).
        ///        The first time a text shows one of its characters in a font and size whose fontset lacks that block, the block
        ///        is added to the fontset from the font itself, so a text keeps its look in every script its font has; the
        ///        character set's font (SetCharsetFont) draws the characters the font lacks. A name given again replaces its
        ///        blocks.
        static void AddCharset(std::string_view name, std::span<const u32> blocks);

        /// @brief Sets the font drawing the characters of a character set's blocks that a text's own font lacks. Fontsets that
        ///        opened it already keep theirs.
        static void SetCharsetFont(std::string_view charset, std::string_view fontFamily);

        /// @brief Sets the context glyphs are uploaded with when none is current, which shares its textures with every window.
        ///        Window hands over the first window's context and passes it on when that window goes.
        static void SetUploadContext(Surface* context);

    private:
        /// @brief Makes the upload context current for its lifetime when no context is, so glyphs can be uploaded at any time.
        struct UploadContextScope
        {
            UploadContextScope();
            ~UploadContextScope();
            UploadContextScope(const UploadContextScope&) = delete;
            UploadContextScope& operator=(const UploadContextScope&) = delete;

            /// @brief Returns whether a context is current, so GL can be called.
            bool HasContext() const;

            bool _isMadeCurrent { false };
        };

        FontManager() = default;
        static FontManager& getInstance()
        {
            static FontManager instance;
            return instance;
        }

        ~FontManager();

        static i32 initFreeTypeLibrary();
        static bool isFontLoaded(std::string_view fontFamily, const u32 sizeKey, const PlatformBridge::Fonts::Slant slant, const PlatformBridge::Fonts::Weight weight);

        /// @brief Opens a font file with the reader for its kind: a bitmap font's glyph table, else a font FreeType reads,
        ///        whose library is started with the first one.
        /// @return nullptr when it can't be opened.
        static std::unique_ptr<IGlyphSource> openSource(const PlatformBridge::Fonts::FontProperty& property, const PlatformBridge::Fonts::Weight weight);

        /// @brief The font of a family closest to the style among the given ones: the same slant first, then the closest weight.
        /// @return nullptr when none is of the family.
        static const PlatformBridge::Fonts::FontProperty* findClosestStyle(std::span<const PlatformBridge::Fonts::FontProperty> fonts, std::string_view fontFamily, const PlatformBridge::Fonts::Slant slant, const PlatformBridge::Fonts::Weight weight);

        /// @brief The font file of a family closest to the style, among the ones the app added (AddFontFile), else the installed ones.
        /// @return false when there's none of the family.
        static bool findFontProperty(std::string_view fontFamily, const PlatformBridge::Fonts::Slant slant, const PlatformBridge::Fonts::Weight weight, PlatformBridge::Fonts::FontProperty* property);

        /// @brief The font file shown for a family: its own, or for a family that isn't installed the default font's, else the
        ///        first loaded font's, else a font every system of the platform has, else the first one installed.
        static PlatformBridge::Fonts::FontProperty resolveFontProperty(std::string_view fontFamily, const PlatformBridge::Fonts::Slant slant, const PlatformBridge::Fonts::Weight weight);

        /// @brief GL's unpacking state and texture binding, as an upload found them.
        struct UploadState
        {
            i32 _Alignment { 4 },
                _RowLength { 0 },
                _Texture { 0 };
        };

        /// @brief Sets the unpacking for tightly packed single-byte rows, and returns what it was, for endUpload.
        static UploadState beginUpload();
        static void endUpload(const UploadState& state);

        /// @brief Has the GPU take what was uploaded so far, before another window's context draws with it.
        static void flushUploads();

        /// @brief The first code point of the Unicode block holding the code point, which keys the font's glyph blocks; 0 when none holds it.
        static u32 blockKeyOf(const u32 codePoint);

        /// @brief A block's glyph for a code point its source draws unshaped, rendered the first time.
        static const Glyph* findBlockGlyph(GlyphBlock& block, const u32 codePoint);

        /// @brief That glyph widened by width pixels for a text outline, rendered the first time.
        static const Glyph* findBlockGlyphOutline(GlyphBlock& block, const u32 codePoint, const f32 width);

        /// @brief Renders one glyph of a block into its pages, and keeps it
        static const Glyph* loadGlyph(GlyphBlock& block, const u32 codePoint);

        /// @brief Puts a rendered glyph onto a page of the block and fills in where it is and how big, scaled to the font's size.
        static void storeGlyph(GlyphBlock& block, const GlyphBitmap& bitmap, Glyph* glyph);

        /// @brief The key of a shadow glyph in its block: whether it is a shaped glyph's index or a code point, the blur and the
        ///        outline width in 1/16 px (15 and 16 bits), and the index or code point.
        static u64 shadowGlyphKey(const PlacedGlyph& placed, const f32 blur, const f32 outlineWidth);

        /// @brief Renders the shape a placed glyph's shadow is cast by: the glyph, or its outline when width is above 0.
        static bool renderShadowShape(GlyphBlock& block, const PlacedGlyph& placed, const f32 outlineWidth, GlyphBitmap* bitmap);

        /// @brief Renders a glyph (a shaped glyph's index, or else a code point) widened by width pixels for an outline. Its shape
        ///        stroked, or, for one with no shape to stroke (a color emoji's, a bitmap font's), its coverage grown (growCoverage)
        static bool renderOutlineShape(IGlyphSource& source, const bool isShaped, const u32 glyph, const f32 width, GlyphBitmap* bitmap);

        /// @brief Grows a rendered glyph's coverage (a color glyph's alpha) by width pixels on every side, full out to the width
        ///        and smoothed over the pixel past it, the bitmap grown with it
        static void growCoverage(const f32 width, GlyphBitmap* bitmap);

        /// @brief Turns a rendered glyph into its shadow: coverage only (a color glyph's alpha), grown and blurred so its edges
        ///        fade over blur pixels, a Gaussian whose spread is a quarter of the blur.
        static void castShadow(const f32 blur, GlyphBitmap* bitmap);

        /// @brief The key of an inner glow glyph in its block. Whether it is a shaped glyph's index or a code point, the width
        ///        in 1/16 px (13 bits), the offset in whole pixels (9 bits each), and the index or code point.
        static u64 innerGlowGlyphKey(const PlacedGlyph& placed, const f32 width, const IntVector2& offset);

        /// @brief Turns a rendered glyph into its inner glow. Its coverage times how near each pixel lies to the edges moved by
        ///        offset (whole pixels, y up), full at them and nothing width pixels in
        static void castInnerGlow(const f32 width, const IntVector2& offset, GlyphBitmap* bitmap);

        /// @brief Keeps a rendered glyph's coverage only. A color glyph's alpha
        static void toCoverage(GlyphBitmap* bitmap);

        /// @brief Blurs a coverage bitmap with a Gaussian of the given spread into a buffer grown by reach on every side
        static std::vector<f32> blurCoverage(const GlyphBitmap& bitmap, const f32 spread, const i32 reach);

        /// @brief The block of the font covering a character: its Unicode block's, else the one of a font loaded whole.
        ///        nullptr when none does.
        static GlyphBlock* findBlock(const GlyphAtlas& atlas, const u32 codePoint);

        /// @brief The block whose font draws a character: its own block's, if that font has it, else its character set's font's,
        ///        else the first other font of the fontset that has it (in the order of their blocks), else the default font's.
        ///        When none has it, its own block, which draws the font's "missing" glyph, or nullptr when no block covers it.
        ///        A character shown as an emoji (isEmojiStyle) asks its character set's font first, so a text font's
        ///        black-and-white 🐱 doesn't come before the emoji font's
        static GlyphBlock* findDrawingBlock(const FontInfo& font, GlyphAtlas& atlas, const u32 codePoint, const bool isEmojiStyle);

        /// @brief The block of a character's character set's font, when that font has the character, nullptr otherwise
        static GlyphBlock* findCharsetFontBlock(const FontInfo& font, GlyphAtlas& atlas, const u32 codePoint);

        /// @brief The first of the system's fallback fonts (PlatformBridge::Fonts::GetFallbackFonts) that has the character, opened
        ///        at the atlas's size: the system's own way to draw what none of the text's fonts has, as Android draws CJK and
        ///        emoji. nullptr when none has it
        static GlyphBlock* findSystemFallbackBlock(const FontInfo& font, GlyphAtlas& atlas, const u32 codePoint);

        /// @brief The block of a system fallback font, opened the first time it's asked for
        static GlyphBlock* getSystemFallbackBlock(const FontInfo& font, GlyphAtlas& atlas, const PlatformBridge::Fonts::FontProperty& property);

        /// @brief The default font opened at the atlas's size, kept among its fallback blocks; nullptr when it's one of the
        ///        fontset's own fonts (asked already) or can't be opened.
        static GlyphBlock* getDefaultFontBlock(const FontInfo& font, GlyphAtlas& atlas);

        /// @brief A character set (AddCharset). Its blocks by their first code points, and the family drawing what a text's own
        ///        font lacks of them, empty for none
        struct Charset
        {
            std::string _Name {};
            std::vector<u32> _BlockKeys {};
            std::string _FontFamily {};
        };

        /// @brief The character set holding the block, or nullptr when none does
        static const Charset* findCharset(const u32 blockKey);

        /// @brief Adds the block holding the character to the fontset from the font itself, else, when the font can't be opened
        ///        for it, from its character set's font, the first time a text in this font and size needs it. nullptr when no
        ///        character set has the block, or it was tried already
        static GlyphBlock* loadCharsetBlock(const FontInfo& font, GlyphAtlas& atlas, const u32 codePoint);

        /// @brief The character set's font for the block holding the character, opened at the atlas's size the first time it's
        ///        asked for and kept in the atlas. nullptr when no character set has the block, its font is the text's own or
        ///        none, or it can't be opened.
        static GlyphBlock* getCharsetFallbackBlock(const FontInfo& font, GlyphAtlas& atlas, const u32 codePoint);

        /// @brief Adds a block of another family to the atlas, at the given size: what ExtendFontset and the character sets do
        /// @return false when the family couldn't be loaded.
        static bool extendAtlas(GlyphAtlas& atlas, std::string_view fontFamilyExtension, const f32 pixels, const PlatformBridge::Fonts::Slant slant, const PlatformBridge::Fonts::Weight weight, const u32 codePointFirst, const u32 codePointLast);

        /// @brief Opens a block of a family at the given size into block, scaled to the atlas's size: what extendAtlas and the
        ///        character sets' fonts load.
        /// @return false when the family couldn't be loaded, leaving block as it was.
        static bool loadBlock(const GlyphAtlas& atlas, std::string_view fontFamily, const f32 pixels, const PlatformBridge::Fonts::Slant slant, const PlatformBridge::Fonts::Weight weight, const u32 codePointFirst, const u32 codePointLast, GlyphBlock& block);

        /// @brief Whether a character belongs to the character before it rather than starting a run of its own: joiners,
        ///        variation selectors, combining marks, skin tones and the tags of subdivision flags.
        static bool isAttaching(const u32 codePoint);

        /// @brief Whether a character is shown as an emoji without a variation selector after it (Unicode's
        ///        Emoji_Presentation): 🐱, and ☕ are, ❤ and ☘ only with U+FE0F after them
        static bool isEmojiPresentation(const u32 codePoint);

        /// @brief Where a glyph goes: the page, its side and the glyph's top left corner on it.
        struct GlyphSlot
        {
            u32 _TextureID { 0 },
                _Side { 0 },
                _X { 0 },
                _Y { 0 };
        };

        /// @brief Finds room for a glyph this big on the pages of its pixel format: on a shelf of about its height, else on a
        ///        new shelf, else on a new page.
        /// @return false for a glyph bigger than the biggest page, which then draws nothing.
        static bool findGlyphSlot(const u32 width, const u32 height, const GlyphPixelFormat format, const GlyphFilter filter, GlyphSlot* slot);

        /// @brief The pages holding glyphs of the pixel format and filter. Color glyphs are always smoothed.
        static std::vector<GlyphPage>& getPages(const GlyphPixelFormat format, const GlyphFilter filter);

        /// @brief Adds an empty page of the pixel format and filter, side pixels wide and high.
        static void addGlyphPage(const u32 side, const GlyphPixelFormat format, const GlyphFilter filter);

        /// @brief Creates the texture of an empty page, all of it cleared.
        static u32 createPageTexture(const u32 side, const GlyphPixelFormat format, const GlyphFilter filter);

        /// @brief Copies a rendered glyph's pixels into its slot.
        static void uploadGlyph(const GlyphSlot& slot, const GlyphBitmap& bitmap);

        static inline std::list<FontInfo> _fonts {};
        static inline std::vector<PlatformBridge::Fonts::FontProperty> _addedFonts {}; // AddFontFile's
        static inline std::vector<Charset> _charsets {};
        static inline FT_LibraryRec_* _ft { nullptr };
        static inline std::string _defaultFontFamily;
        static inline Surface* _uploadContext { nullptr };
        static inline bool _hasUnflushedUploads { false };
        static inline std::vector<GlyphPage>
            _pages {}, // one byte per pixel
            _nearestPages {}, // one byte per pixel, drawn unsmoothed
            _colorPages {}; // four bytes per pixel, for color glyphs
#if defined(RFG_RENDERER_LIBOGC)
        static constexpr u32
            _firstPageSide { 512 }, // 256 KB of the console's 24 MB
            _pageSide { 512 },
            _firstColorPageSide { 256 }, // 256 KB
            _colorPageSide { 256 },
            _maxPageSide { 1024 }; // the biggest texture GX takes
#else
        static constexpr u32
            _firstPageSide { 1024 }, // 1 MB
            _pageSide { 2048 }, // 4 MB, for the pages after the first
            _firstColorPageSide { 512 }, // 1 MB
            _colorPageSide { 1024 }, // 4 MB
            _maxPageSide { 8192 }; // for a single glyph bigger than a page
#endif
        static constexpr u32
            _shelfHeightStep { 4 }, // shelf heights are multiples of it
            _wholeFontKey { 0 }, // no Unicode block's key (blockKeyOf)
            _lastCodePoint { 0x10FFFF };
        static constexpr f32
            _pixelsPerInch { 96.0f },
            _pointsPerInch { 72.0f };
#if defined(_WIN32)
        static constexpr std::string_view _lastResortFamily { "Arial" };
#elif defined(TARGET_PLATFORM_ANDROID)
        static constexpr std::string_view _lastResortFamily { "Roboto" };
#else
        static constexpr std::string_view _lastResortFamily { "DejaVu Sans" };
#endif
    };
}