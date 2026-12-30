#include "FontManager.hpp"
#include "Surface.hpp"
#include "BitmapGlyphSource.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <limits>
#include <print>
#if RETROFUTURAGUI_FREETYPE
    #include "FreeTypeGlyphSource.hpp"
    #include <ft2build.h>
    #include FT_FREETYPE_H
#endif

RetroFuturaGUI::FontManager::~FontManager()
{
#if RETROFUTURAGUI_FREETYPE
    if(_ft)
        FT_Done_FreeType(_ft);
#endif
}

i32 RetroFuturaGUI::FontManager::Init()
{
    return initFreeTypeLibrary();
}

bool RetroFuturaGUI::FontManager::isFontLoaded(std::string_view fontFamily, const u32 sizeKey, const PlatformBridge::Fonts::Slant slant, const PlatformBridge::Fonts::Weight weight)
{
    for(const auto& fontInfo : _fonts)
        if(fontInfo._Family == fontFamily
            && 0 < fontInfo._Atlasses.count(sizeKey)
            && fontInfo._Slant == slant
            && fontInfo._Weight == weight)
            return true;

    return false;
}

bool RetroFuturaGUI::FontManager::AddFontFile(std::string_view path)
{
    if(!BitmapGlyphSource::IsGlyphTable(path))
    {
        std::println("ERROR::FONTMANAGER: {}: only a bitmap font's glyph table (.txt) can be added", path);
        return false;
    }

    const std::unique_ptr<BitmapGlyphSource> source { BitmapGlyphSource::Open(path) };

    if(!source)
        return false;

    const std::string& name { source->GetName() };
    std::erase_if(_addedFonts, [&name](const PlatformBridge::Fonts::FontProperty& font) { return name == font._Name; });
    _addedFonts.push_back(PlatformBridge::Fonts::FontProperty
    {
        ._Name = name,
        ._Path = std::string(path),
        ._Style = {},
        ._Weight = PlatformBridge::Fonts::Weight::Normal,
        ._Slant = PlatformBridge::Fonts::Slant::Roman,
        ._FaceIndex = 0
    });

    return true;
}

std::unique_ptr<RetroFuturaGUI::IGlyphSource> RetroFuturaGUI::FontManager::openSource(const PlatformBridge::Fonts::FontProperty& property, const PlatformBridge::Fonts::Weight weight)
{
    if(BitmapGlyphSource::IsGlyphTable(property._Path))
        return BitmapGlyphSource::Open(property._Path);

#if RETROFUTURAGUI_FREETYPE
    if(!_ft)
        initFreeTypeLibrary();

    if(!_ft)
        return nullptr;

    return FreeTypeGlyphSource::Open(_ft, property._Path, property._FaceIndex, weight);
#else
    return nullptr; //this build reads bitmap fonts only.
#endif
}

const PlatformBridge::Fonts::FontProperty* RetroFuturaGUI::FontManager::findClosestStyle(std::span<const PlatformBridge::Fonts::FontProperty> fonts, std::string_view fontFamily, const PlatformBridge::Fonts::Slant slant, const PlatformBridge::Fonts::Weight weight)
{
    const PlatformBridge::Fonts::FontProperty* closest { nullptr };
    i32 closestDistance { std::numeric_limits<i32>::max() };

    //Upright against slanted counts most, italic against oblique less, then each step of weight
    for(const PlatformBridge::Fonts::FontProperty& font : fonts)
    {
        if(font._Name != fontFamily)
            continue;

        const bool
            isSlanted { PlatformBridge::Fonts::Slant::Roman != font._Slant },
            isSlantWanted { PlatformBridge::Fonts::Slant::Roman != slant };
        const i32 distance { (isSlanted != isSlantWanted ? 100000 : font._Slant != slant ? 10000 : 0)
            + std::abs(static_cast<i32>(font._Weight) - static_cast<i32>(weight)) };

        if(distance >= closestDistance)
            continue;

        closest = &font;
        closestDistance = distance;
    }

    return closest;
}

bool RetroFuturaGUI::FontManager::findFontProperty(std::string_view fontFamily, const PlatformBridge::Fonts::Slant slant, const PlatformBridge::Fonts::Weight weight, PlatformBridge::Fonts::FontProperty* property)
{
    const PlatformBridge::Fonts::FontProperty* closest { findClosestStyle(_addedFonts, fontFamily, slant, weight) };

    if(!closest)
        closest = findClosestStyle(PlatformBridge::Fonts::GetFontProperties(), fontFamily, slant, weight);

    if(!closest)
        return false;

    if(property)
        *property = *closest;

    return true;
}

PlatformBridge::Fonts::FontProperty RetroFuturaGUI::FontManager::resolveFontProperty(std::string_view fontFamily, const PlatformBridge::Fonts::Slant slant, const PlatformBridge::Fonts::Weight weight)
{
    PlatformBridge::Fonts::FontProperty property {};

    if(findFontProperty(fontFamily, slant, weight, &property))
        return property;

    //The first loaded font's own file, not the name it was asked for, which may itself have stood in for another
    const std::string firstLoadedFamily { _fonts.empty() ? std::string {} : _fonts.front()._FontProperty._Name };

    for(const std::string_view standIn : { std::string_view(_defaultFontFamily), std::string_view(firstLoadedFamily), _lastResortFamily })
    {
        if(standIn.empty() || standIn == fontFamily)
            continue;

        if(!findFontProperty(standIn, slant, weight, &property))
            continue;

#ifndef NDEBUG
        std::println("Font family \"{0}\" isn't installed; \"{1}\" is shown in its place", fontFamily, standIn);
#endif
        return property;
    }

    const std::vector<PlatformBridge::Fonts::FontProperty>& fonts { PlatformBridge::Fonts::GetFontProperties() };

    if(!fonts.empty())
        return fonts.front();

    //A console has no installed fonts, only the ones the app added
    return _addedFonts.empty() ? PlatformBridge::Fonts::FontProperty {} : _addedFonts.front();
}

RetroFuturaGUI::FontManager::LoadFontResult RetroFuturaGUI::FontManager::LoadFont(std::string_view fontFamily, const f32 size, const FontSizeUnit sizeUnit, const PlatformBridge::Fonts::Slant slant, const PlatformBridge::Fonts::Weight weight, const u32 codePointFirst, const u32 codePointLast, const bool extendMode)
{
    const f32 pixels { ToPixels(size, sizeUnit) };
    const u32 sizeKey { FontSizeToKey(pixels) };

    if(!extendMode)
        if(isFontLoaded(fontFamily, sizeKey, slant, weight))
            return LoadFontResult::FontAlreadyLoaded;

    const PlatformBridge::Fonts::FontProperty fontProperty { resolveFontProperty(fontFamily, slant, weight) };

    if (fontProperty._Path.empty())
    {
        std::println("ERROR::FREETYPE: No font path");
        return LoadFontResult::FontNotFound;
    }

    std::unique_ptr<IGlyphSource> source { openSource(fontProperty, weight) };

    if (!source || !source->SetPixelSize(pixels))
    {
        std::println("ERROR::FREETYPE: Failed to load font");
        return LoadFontResult::FreeTypeError;
    }

    FontInfo& font { _fonts.emplace_back() };
    font._Family = fontFamily;
    font._Slant = slant;
    font._Weight = weight;
    font._FontProperty = fontProperty;
    GlyphAtlas& atlas { font._Atlasses[sizeKey] };
    atlas._FontSize = source->GetPixelSize(); //a font with fixed sizes renders its closest one, and Text scales it
    atlas._Metrics = source->GetMetrics();

    //No glyph is rendered now: each one is rendered into the block's pages when it's first shown, so a block costs
    //nothing until its characters are used. A bitmap font holds only the characters it was baked with, so all of them are
    //one block; as part of another fontset it draws just the block asked for
    const bool isWhole { !extendMode && BitmapGlyphSource::IsGlyphTable(fontProperty._Path) };
    atlas._GlyphBlocks[isWhole ? _wholeFontKey : codePointFirst] =
    {
        ._CodePointFirst = isWhole ? 0 : codePointFirst,
        ._CodePointLast = isWhole ? _lastCodePoint : codePointLast,
        ._Glyphs = {},
        ._OutlineGlyphs = {},
        ._IndexGlyphs = {},
        ._IndexOutlineGlyphs = {},
        ._ShadowGlyphs = {},
        ._InnerGlowGlyphs = {},
        ._FontFile = fontProperty._Path + "#" + std::to_string(fontProperty._FaceIndex),
        ._Source = std::move(source),
        ._Scale = 1.0f
    };

    return LoadFontResult::Success;
}

i32 RetroFuturaGUI::FontManager::initFreeTypeLibrary()
{
#if RETROFUTURAGUI_FREETYPE
    i32 err = FT_Init_FreeType(&_ft);

    if (0 == err)
        return 0;

    std::println("ERROR::FREETYPE: Could not init FreeType Library");
    return -1;
#else
    return 0;
#endif
}

const RetroFuturaGUI::FontInfo* RetroFuturaGUI::FontManager::GetFontInfo(std::string_view fontFamily, const f32 size, const FontSizeUnit sizeUnit, const PlatformBridge::Fonts::Slant slant, const PlatformBridge::Fonts::Weight weight)
{
    const u32 sizeKey { FontSizeToKey(ToPixels(size, sizeUnit)) };

    //Twice at most: the font may only be loaded in between
    for(uSize attempt { 0 }; 2 > attempt; ++attempt)
    {
        for (const auto& font : _fonts)
        {
            if (font._Family == fontFamily
                && 0 < font._Atlasses.count(sizeKey)
                && font._Slant == slant
                && font._Weight == weight)
            {
                return &font;
            }
        }

        if(0 < attempt || Success != LoadFont(fontFamily, size, sizeUnit, slant, weight, BasicLatinFirst, BasicLatinLast))
            break;
    }

    return nullptr;
}

std::string RetroFuturaGUI::FontManager::GetDefaultFontFamily()
{
    if(!_defaultFontFamily.empty())
        return _defaultFontFamily;

    if(!_fonts.empty())
        return _fonts.front()._FontProperty._Name;

    return std::string(_lastResortFamily);
}

void RetroFuturaGUI::FontManager::SetDefaultFont(std::string_view fontFamily, const f32 size, const FontSizeUnit sizeUnit, const PlatformBridge::Fonts::Slant slant, const PlatformBridge::Fonts::Weight weight, const u32 codePointFirst, const u32 codePointLast)
{
    _defaultFontFamily = fontFamily;
    LoadFont(fontFamily, size, sizeUnit, slant, weight, codePointFirst, codePointLast);
}

std::vector<f32> RetroFuturaGUI::FontManager::GetOfferedSizes(std::string_view fontFamily, const PlatformBridge::Fonts::Slant slant, const PlatformBridge::Fonts::Weight weight, const FontSizeUnit sizeUnit)
{
    const PlatformBridge::Fonts::FontProperty fontProperty { resolveFontProperty(fontFamily, slant, weight) };
    const std::unique_ptr<IGlyphSource> source { openSource(fontProperty, weight) };

    if(!source)
        return {};

    std::vector<f32> sizes { source->GetPixelSizes() };

    for(f32& size : sizes)
        size = FromPixels(size, sizeUnit);

    return sizes;
}

u32 RetroFuturaGUI::FontManager::FontSizeToKey(const f32 pixels)
{
    return static_cast<u32>(std::max(1L, std::lround(pixels * 64.0f)));
}

void RetroFuturaGUI::FontManager::SetUploadContext(Surface* context)
{
    _uploadContext = context;
}

RetroFuturaGUI::FontManager::UploadContextScope::UploadContextScope()
{
    if(Surface::GetCurrent())
        return;

    if(!_uploadContext)
        return;

    Surface::MakeCurrent(_uploadContext);
    _isMadeCurrent = true;
}

RetroFuturaGUI::FontManager::UploadContextScope::~UploadContextScope()
{
    if(!_isMadeCurrent)
        return;

    //Flushed now, since FlushGlyphUploads may later run with no context current
    if(_hasUnflushedUploads)
        flushUploads();

    _hasUnflushedUploads = false;
    Surface::MakeCurrent(nullptr);
}

bool RetroFuturaGUI::FontManager::UploadContextScope::HasContext() const
{
    return nullptr != Surface::GetCurrent();
}

const RetroFuturaGUI::Glyph* RetroFuturaGUI::FontManager::GetGlyph(const GlyphAtlas& atlas, const u32 codePoint)
{
    // Search through all glyph blocks in the atlas for the glyph
    for (const auto& [blockKey, glyphBlock] : atlas._GlyphBlocks)
    {
        auto iter = glyphBlock._Glyphs.find(codePoint);
        if (iter != glyphBlock._Glyphs.end())
            return &iter->second;
    }
    return nullptr;
}

const RetroFuturaGUI::Glyph* RetroFuturaGUI::FontManager::FindGlyph(const FontInfo& font, const u32 sizeKey, const u32 codePoint)
{
    const auto atlas { font._Atlasses.find(sizeKey) };

    if(font._Atlasses.end() == atlas)
        return nullptr;

    GlyphBlock* block { findBlock(atlas->second, codePoint) };

    if(!block)
        return nullptr;

    return findBlockGlyph(*block, codePoint);
}

bool RetroFuturaGUI::FontManager::HasCharacter(const FontInfo& font, const u32 sizeKey, const u32 codePoint)
{
    const auto found { font._Atlasses.find(sizeKey) };

    if(font._Atlasses.end() == found)
        return false;

    /*Not const since looking for a character can load more of the font into the atlas.
      Characters no font has aren't remembered, so asking for many of them takes no memory*/
    GlyphAtlas& atlas { const_cast<GlyphAtlas&>(found->second) };

    if(!findBlock(atlas, codePoint))
        loadCharsetBlock(font, atlas, codePoint);

    for(const auto& [blockKey, block] : atlas._GlyphBlocks)
    {
        if(block._Source && block._Source->HasGlyph(codePoint))
            return true;
    }

    if(findCharsetFontBlock(font, atlas, codePoint))
        return true;

    const GlyphBlock* defaultFont { getDefaultFontBlock(font, atlas) };

    if(!defaultFont)
        return false;

    return defaultFont->_Source && defaultFont->_Source->HasGlyph(codePoint);
}

const RetroFuturaGUI::Glyph* RetroFuturaGUI::FontManager::findBlockGlyph(GlyphBlock& block, const u32 codePoint)
{
    const auto glyph { block._Glyphs.find(codePoint) };

    if(block._Glyphs.end() != glyph)
        return &glyph->second;

    return loadGlyph(block, codePoint);
}

void RetroFuturaGUI::FontManager::FlushGlyphUploads()
{
    if(!_hasUnflushedUploads)
        return;

    if(!Surface::GetCurrent())
        return;

    flushUploads();
    _hasUnflushedUploads = false;
}

u32 RetroFuturaGUI::FontManager::blockKeyOf(const u32 codePoint)
{
    static_assert(std::ranges::is_sorted(UnicodeBlocks), "the blocks are searched by halving, so they have to be in order");

    //The last block starting at or before the code point, if the code point is within it
    const auto after { std::upper_bound(UnicodeBlocks.begin(), UnicodeBlocks.end(), codePoint, [](const u32 point, const std::pair<u32, u32>& block) { return point < block.first; }) };

    if(UnicodeBlocks.begin() == after)
        return 0;

    const std::pair<u32, u32>& block { *(after - 1) };
    return codePoint <= block.second ? block.first : 0;
}

const RetroFuturaGUI::Glyph* RetroFuturaGUI::FontManager::loadGlyph(GlyphBlock& block, const u32 codePoint)
{
    if(!block._Source)
        return nullptr;

    if(block._CodePointFirst > codePoint || block._CodePointLast < codePoint)
        return nullptr;

    //The glyph goes into a texture, so it waits for a context; without one it's asked for again next time
    const UploadContextScope context {};

    if(!context.HasContext())
        return nullptr;

    Glyph glyph;
    glyph._CodePoint = codePoint;
    GlyphBitmap bitmap {};

    //A code point the font lacks renders its empty box. Kept like any other glyph, a failed one too, so neither is rendered
    //again
    if(block._Source->RenderGlyph(codePoint, &bitmap))
        storeGlyph(block, bitmap, &glyph);

    return &block._Glyphs.emplace(codePoint, glyph).first->second;
}

const RetroFuturaGUI::Glyph* RetroFuturaGUI::FontManager::FindGlyphOutline(const FontInfo& font, const u32 sizeKey, const u32 codePoint, const f32 width)
{
    const auto atlas { font._Atlasses.find(sizeKey) };

    if(font._Atlasses.end() == atlas)
        return nullptr;

    GlyphBlock* block { findBlock(atlas->second, codePoint) };

    if(!block)
        return nullptr;

    return findBlockGlyphOutline(*block, codePoint, width);
}

const RetroFuturaGUI::Glyph* RetroFuturaGUI::FontManager::findBlockGlyphOutline(GlyphBlock& block, const u32 codePoint, const f32 width)
{
    const u64 outlineKey { static_cast<u64>(FontSizeToKey(width)) << 32 | codePoint };
    const auto outline { block._OutlineGlyphs.find(outlineKey) };

    if(block._OutlineGlyphs.end() != outline)
        return &outline->second;

    if(!block._Source)
        return nullptr;

    if(block._CodePointFirst > codePoint || block._CodePointLast < codePoint)
        return nullptr;

    const UploadContextScope context {};

    if(!context.HasContext())
        return nullptr;

    Glyph glyph;
    glyph._CodePoint = codePoint;
    GlyphBitmap bitmap {};

    //Widened at the source's own size, so the outline is as wide as asked once the glyph is scaled to the font's size, kept
    //when it fails too, so it isn't tried again
    if(renderOutlineShape(*block._Source, false, codePoint, width / block._Scale, &bitmap))
        storeGlyph(block, bitmap, &glyph);

    return &block._OutlineGlyphs.emplace(outlineKey, glyph).first->second;
}

void RetroFuturaGUI::FontManager::storeGlyph(GlyphBlock& block, const GlyphBitmap& bitmap, Glyph* glyph)
{
    //Measured at the font's size: a source drawing at a fixed size of its own is scaled to it
    const f32 scale { block._Scale };
    glyph->_Advance = static_cast<u32>(std::lround(bitmap._Advance * scale));
    glyph->_Bearing[0] = static_cast<i32>(std::lround(bitmap._BearingX * scale));
    glyph->_Bearing[1] = static_cast<i32>(std::lround(bitmap._BearingY * scale));
    glyph->_BearingX = static_cast<u32>(glyph->_Bearing[0]);
    glyph->_BearingY = static_cast<u32>(glyph->_Bearing[1]);
    glyph->_IsColor = GlyphPixelFormat::Color == bitmap._Format;

    //A space has no picture, and a glyph bigger than the biggest page draws nothing; both keep their advance
    if(0 == bitmap._Width || 0 == bitmap._Height)
        return;

    GlyphSlot slot {};

    if(!findGlyphSlot(bitmap._Width, bitmap._Height, bitmap._Format, block._Source ? block._Source->GetFilter() : GlyphFilter::Smooth, &slot))
        return;

    uploadGlyph(slot, bitmap);
    _hasUnflushedUploads = true;

    const f32 side { static_cast<f32>(slot._Side) };
    glyph->_Size[0] = static_cast<i32>(std::lround(bitmap._Width * scale));
    glyph->_Size[1] = static_cast<i32>(std::lround(bitmap._Height * scale));
    glyph->_OriginX = slot._X;
    glyph->_OriginY = slot._Y;
    glyph->_EndX = slot._X + bitmap._Width;
    glyph->_EndY = slot._Y + bitmap._Height;
    glyph->_UV[0] = static_cast<f32>(glyph->_OriginX) / side;
    glyph->_UV[1] = static_cast<f32>(glyph->_OriginY) / side;
    glyph->_UV[2] = static_cast<f32>(glyph->_EndX) / side;
    glyph->_UV[3] = static_cast<f32>(glyph->_EndY) / side;
    glyph->_TextureID = slot._TextureID;
}

bool RetroFuturaGUI::FontManager::findGlyphSlot(const u32 width, const u32 height, const GlyphPixelFormat format, const GlyphFilter filter, GlyphSlot* slot)
{
    if(!slot)
        return false;

    const bool isColor { GlyphPixelFormat::Color == format };
    std::vector<GlyphPage>& pages { getPages(format, filter) };
    GlyphPage* page { nullptr };
    GlyphShelf* shelf { nullptr };

    //The shelf closest to the glyph's height, among those with room that it leaves at most a quarter empty: glyphs of one
    //font and size then fill shelves together, whichever block they come from
    const u32 toleratedWaste { std::max(height / 4, _shelfHeightStep) };

    for(GlyphPage& eachPage : pages)
    {
        for(GlyphShelf& eachShelf : eachPage._Shelves)
        {
            if(eachShelf._Height < height || toleratedWaste < eachShelf._Height - height)
                continue;

            if(eachPage._Side < eachShelf._PenX + width + 1)
                continue;

            if(shelf && shelf->_Height <= eachShelf._Height)
                continue;

            page = &eachPage;
            shelf = &eachShelf;
        }
    }

    if(!shelf)
    {
        //A new shelf on the first page with room below its shelves.
        for(GlyphPage& eachPage : pages)
        {
            if(eachPage._Side < width + 2 || eachPage._Side < eachPage._NextShelfY + height + 1)
                continue;

            page = &eachPage;
            break;
        }

        if(!page)
        {
            //The first page is small, for an app showing little text. The ones after it are bigger. A glyph bigger than
            //that gets a page it fits on
            u32 side { pages.empty() ? (isColor ? _firstColorPageSide : _firstPageSide) : (isColor ? _colorPageSide : _pageSide) };

            while(side < width + 2 || side < height + 2)
            {
                if(_maxPageSide <= side)
                    return false;

                side <<= 1;
            }

            addGlyphPage(side, format, filter);
            page = &pages.back();
        }

        //A little taller than the glyph, so glyphs close to its height share the shelf
        const u32
            steppedHeight { (height + _shelfHeightStep - 1) / _shelfHeightStep * _shelfHeightStep },
            room { page->_Side - page->_NextShelfY - 1 };
        page->_Shelves.push_back(GlyphShelf { ._Y = page->_NextShelfY, ._Height = std::min(steppedHeight, room), ._PenX = 1 });
        shelf = &page->_Shelves.back();
        page->_NextShelfY += shelf->_Height + 1; //a pixel between shelves, as between glyphs.
    }

    *slot = GlyphSlot { ._TextureID = page->_TextureID, ._Side = page->_Side, ._X = shelf->_PenX, ._Y = shelf->_Y };
    shelf->_PenX += width + 1; //a pixel between glyphs, so filtering doesn't pick up the neighbor's edge
    return true;
}

std::vector<RetroFuturaGUI::GlyphPage>& RetroFuturaGUI::FontManager::getPages(const GlyphPixelFormat format, const GlyphFilter filter)
{
    if(GlyphPixelFormat::Color == format)
        return _colorPages;

    return GlyphFilter::Nearest == filter ? _nearestPages : _pages;
}

void RetroFuturaGUI::FontManager::addGlyphPage(const u32 side, const GlyphPixelFormat format, const GlyphFilter filter)
{
    getPages(format, filter).push_back(GlyphPage { ._TextureID = createPageTexture(side, format, filter), ._Side = side, ._NextShelfY = 1, ._Shelves = {} });
}

const std::list<RetroFuturaGUI::FontInfo>& RetroFuturaGUI::FontManager::GetFonts()
{
    return _fonts;
}

void RetroFuturaGUI::FontManager::ExtendFontset(std::string_view fontFamily, std::string_view fontFamilyExtension, const f32 size, const FontSizeUnit sizeUnit, const PlatformBridge::Fonts::Slant slant, const PlatformBridge::Fonts::Weight weight, const u32 codePointFirst, const u32 codePointLast)
{
    const f32 pixels { ToPixels(size, sizeUnit) };
    const u32 sizeKey { FontSizeToKey(pixels) };

    for (auto& font : _fonts)
    {
        if (font._Family == fontFamily
            && 0 < font._Atlasses.count(sizeKey)
            && font._Slant == slant
            && font._Weight == weight)
        {
            extendAtlas(font._Atlasses[sizeKey], fontFamilyExtension, pixels, slant, weight, codePointFirst, codePointLast);
            return;
        }
    }
}

bool RetroFuturaGUI::FontManager::extendAtlas(GlyphAtlas& atlas, std::string_view fontFamilyExtension, const f32 pixels, const PlatformBridge::Fonts::Slant slant, const PlatformBridge::Fonts::Weight weight, const u32 codePointFirst, const u32 codePointLast)
{
    GlyphBlock block {};

    if(!loadBlock(atlas, fontFamilyExtension, pixels, slant, weight, codePointFirst, codePointLast, block))
        return false;

    atlas._GlyphBlocks[codePointFirst] = std::move(block);

    //The new font may have what another font was found to draw
    atlas._FallbackFor.clear();
    return true;
}

bool RetroFuturaGUI::FontManager::loadBlock(const GlyphAtlas& atlas, std::string_view fontFamily, const f32 pixels, const PlatformBridge::Fonts::Slant slant, const PlatformBridge::Fonts::Weight weight, const u32 codePointFirst, const u32 codePointLast, GlyphBlock& block)
{
    if(LoadFont(fontFamily, pixels, FontSizeUnit::Pixels, slant, weight, codePointFirst, codePointLast, true) != LoadFontResult::Success)
        return false;

    GlyphAtlas& loaded { _fonts.back()._Atlasses[FontSizeToKey(pixels)] };
    block = std::move(loaded._GlyphBlocks[codePointFirst]);

    //A font drawing at a fixed size of its own, like a bitmap emoji font, is scaled to the atlas's size, each glyph as  is made
    block._Scale = atlas._FontSize / std::max(loaded._FontSize, 1.0f);
    _fonts.pop_back();
    return true;
}

void RetroFuturaGUI::FontManager::AddCharset(std::string_view name, std::span<const u32> blocks)
{
    std::vector<u32> blockKeys {};

    for(const u32 codePoint : blocks)
    {
        const u32 blockKey { blockKeyOf(codePoint) };

        if(0 != blockKey && !std::ranges::contains(blockKeys, blockKey))
            blockKeys.push_back(blockKey);
    }

    const auto found { std::ranges::find_if(_charsets, [name](const Charset& charset) { return name == charset._Name; }) };

    if(_charsets.end() != found)
    {
        found->_BlockKeys = std::move(blockKeys);
        return;
    }

    _charsets.push_back(Charset { ._Name = std::string(name), ._BlockKeys = std::move(blockKeys), ._FontFamily = {} });
}

void RetroFuturaGUI::FontManager::SetCharsetFont(std::string_view charset, std::string_view fontFamily)
{
    const auto found { std::ranges::find_if(_charsets, [charset](const Charset& set) { return charset == set._Name; }) };

    if(_charsets.end() != found)
    {
        found->_FontFamily = fontFamily;
        return;
    }

    //Named before its blocks: AddCharset fills them in later
    _charsets.push_back(Charset { ._Name = std::string(charset), ._BlockKeys = {}, ._FontFamily = std::string(fontFamily) });
}

const RetroFuturaGUI::FontManager::Charset* RetroFuturaGUI::FontManager::findCharset(const u32 blockKey)
{
    const auto charset { std::ranges::find_if(_charsets, [blockKey](const Charset& set) { return std::ranges::contains(set._BlockKeys, blockKey); }) };

    if(_charsets.end() == charset)
        return nullptr;

    return &*charset;
}

RetroFuturaGUI::GlyphBlock* RetroFuturaGUI::FontManager::loadCharsetBlock(const FontInfo& font, GlyphAtlas& atlas, const u32 codePoint)
{
    const u32 blockKey { blockKeyOf(codePoint) };

    if(0 == blockKey)
        return nullptr;

    const Charset* charset { findCharset(blockKey) };

    if(!charset)
        return nullptr;

    //Each block once per font and size, so a font lacking it isn't opened for every character.
    if(!atlas._CharsetBlocksTried.insert(blockKey).second)
        return nullptr;

    const auto block { std::ranges::find_if(UnicodeBlocks, [blockKey](const std::pair<u32, u32>& range) { return blockKey == range.first; }) };

    if(UnicodeBlocks.end() == block)
        return nullptr;

    //The font itself first, so a text keeps its look in every script its font has; the character set's font draws what it /lacks (getCharsetFallbackBlock)
    const bool isAdded
    {
        extendAtlas(atlas, font._Family, atlas._FontSize, font._Slant, font._Weight, block->first, block->second)
        || (!charset->_FontFamily.empty() && extendAtlas(atlas, charset->_FontFamily, atlas._FontSize, font._Slant, font._Weight, block->first, block->second))
    };

    if(!isAdded)
        return nullptr;

    return findBlock(atlas, codePoint);
}

RetroFuturaGUI::GlyphBlock* RetroFuturaGUI::FontManager::getCharsetFallbackBlock(const FontInfo& font, GlyphAtlas& atlas, const u32 codePoint)
{
    const u32 blockKey { blockKeyOf(codePoint) };

    if(0 == blockKey)
        return nullptr;

    const Charset* charset { findCharset(blockKey) };

    if(!charset)
        return nullptr;

    //Without a font of its own, or with the text's, the character set has nothing the font's own block lacks
    if(charset->_FontFamily.empty() || charset->_FontFamily == font._Family)
        return nullptr;

    //Opened once per font and size; a font that couldn't be opened stays without a source, so it isn't tried again
    const auto [entry, isNew] { atlas._CharsetFallbackBlocks.try_emplace(blockKey) };
    GlyphBlock& fallback { entry->second };

    if(!isNew)
        return fallback._Source ? &fallback : nullptr;

    const auto block { std::ranges::find_if(UnicodeBlocks, [blockKey](const std::pair<u32, u32>& range) { return blockKey == range.first; }) };

    if(UnicodeBlocks.end() == block)
        return nullptr;

    if(!loadBlock(atlas, charset->_FontFamily, atlas._FontSize, font._Slant, font._Weight, block->first, block->second, fallback))
        return nullptr;

    return &fallback;
}

void RetroFuturaGUI::FontManager::ShapeText(const FontInfo& font, const u32 sizeKey, std::u32string_view text, const ShapeDirection direction, std::vector<PlacedGlyph>* glyphs)
{
    if(!glyphs)
        return;

    glyphs->clear();
    const auto found { font._Atlasses.find(sizeKey) };

    if(font._Atlasses.end() == found)
        return;

    //The atlas is the font's, and the fallbacks found for it are kept in it
    GlyphAtlas& atlas { const_cast<GlyphAtlas&>(found->second) };
    const bool isRightToLeft { ShapeDirection::RightToLeft == direction };

    //The block drawing each character. Joiners, variation selectors, skin tones and marks go with the character before them,
    //and so does whatever follows a joiner, so the font sees a whole sequence (⬛ in 🐈‍⬛ is in a block the text may not load)
    std::vector<GlyphBlock*> drawing(text.size(), nullptr);

    for(uSize character { 0 }; character < text.size(); ++character)
    {
        const bool isJoined { 0 < character && drawing[character - 1] != nullptr && (isAttaching(text[character]) || 0x200D == text[character - 1]) };

        if(isJoined)
        {
            drawing[character] = drawing[character - 1];
            continue;
        }

        //U+FE0F after a character asks for its emoji look and U+FE0E for its text look. W/o either, Unicode's default
        const char32_t next { text.size() > character + 1 ? text[character + 1] : U'\0' };
        const bool isEmojiStyle { 0xFE0F == next || (0xFE0E != next && isEmojiPresentation(text[character])) };
        drawing[character] = findDrawingBlock(font, atlas, text[character], isEmojiStyle);
    }

    //One run per font file, shaped at once; right to left the runs are laid out from the last one
    std::vector<std::vector<PlacedGlyph>> runs {};
    std::vector<ShapedGlyph> shaped {};

    for(uSize start { 0 }; start < text.size();)
    {
        GlyphBlock* block { drawing[start] };
        IGlyphSource* source { block ? block->_Source.get() : nullptr };
        uSize end { start + 1 };

        while(end < text.size() && block && drawing[end] && drawing[end]->_FontFile == block->_FontFile)
            ++end;

        std::vector<PlacedGlyph>& run { runs.emplace_back() };

        if(!source || !source->Shape(text.substr(start, end - start), direction, &shaped))
        {
            for(uSize character { start }; character < end; ++character)
            {
                //A joiner or variation selector the font lacks shows nothing, rather than a box for a missing character
                GlyphBlock* drawingBlock { drawing[character] };
                const bool isHidden { isAttaching(text[character]) && source && !source->HasGlyph(text[character]) };
                run.push_back(PlacedGlyph
                {
                    ._Block = isHidden ? nullptr : drawingBlock,
                    ._GlyphIndex = 0,
                    ._CodePoint = text[character],
                    ._Cluster = static_cast<u32>(character),
                    ._Advance = Vector2(0.0f),
                    ._Offset = Vector2(0.0f),
                    ._IsShaped = false,
                    ._IsRightToLeft = isRightToLeft
                });
            }

            if(isRightToLeft)
                std::ranges::reverse(run);

            start = end;
            continue;
        }

        //Measured at the font's size, like the glyphs
        for(const ShapedGlyph& glyph : shaped)
        {
            run.push_back(PlacedGlyph
            {
                ._Block = block,
                ._GlyphIndex = glyph._GlyphIndex,
                ._CodePoint = text[start + glyph._Cluster],
                ._Cluster = static_cast<u32>(start + glyph._Cluster),
                ._Advance = Vector2(glyph._AdvanceX, glyph._AdvanceY) * block->_Scale,
                ._Offset = Vector2(glyph._OffsetX, glyph._OffsetY) * block->_Scale,
                ._IsShaped = true,
                ._IsRightToLeft = isRightToLeft
            });
        }

        start = end;
    }

    if(isRightToLeft)
        std::ranges::reverse(runs);

    for(const std::vector<PlacedGlyph>& run : runs)
        glyphs->insert(glyphs->end(), run.begin(), run.end());
}

RetroFuturaGUI::GlyphBlock* RetroFuturaGUI::FontManager::findCharsetFontBlock(const FontInfo& font, GlyphAtlas& atlas, const u32 codePoint)
{
    GlyphBlock* block { getCharsetFallbackBlock(font, atlas, codePoint) };

    if(!block)
        return nullptr;

    if(!block->_Source)
        return nullptr;

    if(!block->_Source->HasGlyph(codePoint))
        return nullptr;

    return block;
}

RetroFuturaGUI::GlyphBlock* RetroFuturaGUI::FontManager::findDrawingBlock(const FontInfo& font, GlyphAtlas& atlas, const u32 codePoint, const bool isEmojiStyle)
{
    //An emoji in the emoji font first: a text font with a 🐱 of its own (DejaVu Sans has one) would draw it in the text's color
    if(isEmojiStyle)
    {
        if(GlyphBlock* emoji { findCharsetFontBlock(font, atlas, codePoint) })
            return emoji;
    }

    GlyphBlock* own { findBlock(atlas, codePoint) };

    //A block of a character set the fontset doesn't have yet comes in now, the first time a text needs it
    if(!own)
        own = loadCharsetBlock(font, atlas, codePoint);

    if(own && own->_Source && own->_Source->HasGlyph(codePoint))
        return own;

    const auto known { atlas._FallbackFor.find(codePoint) };

    if(atlas._FallbackFor.end() != known)
        return known->second ? known->second : own;

    //The font the character's script is set to draw in, for what the font itself lacks
    if(GlyphBlock* charsetFallback { findCharsetFontBlock(font, atlas, codePoint) })
    {
        atlas._FallbackFor[codePoint] = charsetFallback;
        return charsetFallback;
    }

    //The fontset's other fonts in the order of their blocks, each font file asked once, then the default font
    std::vector<u32> blockKeys {};

    for(const auto& [blockKey, block] : atlas._GlyphBlocks)
        blockKeys.push_back(blockKey);

    std::ranges::sort(blockKeys);
    std::vector<std::string_view> askedFiles {};
    GlyphBlock* fallback { nullptr };

    for(const u32 blockKey : blockKeys)
    {
        GlyphBlock& block { atlas._GlyphBlocks.at(blockKey) };

        if(!block._Source || std::ranges::contains(askedFiles, std::string_view(block._FontFile)))
            continue;

        askedFiles.push_back(block._FontFile);

        if(!block._Source->HasGlyph(codePoint))
            continue;

        fallback = &block;
        break;
    }

    if(!fallback)
    {
        GlyphBlock* defaultFont { getDefaultFontBlock(font, atlas) };

        if(defaultFont && defaultFont->_Source && defaultFont->_Source->HasGlyph(codePoint))
            fallback = defaultFont;
    }

    //Last, the system's own fallback fonts
    if(!fallback)
        fallback = findSystemFallbackBlock(font, atlas, codePoint);

    atlas._FallbackFor[codePoint] = fallback;
    return fallback ? fallback : own;
}

RetroFuturaGUI::GlyphBlock* RetroFuturaGUI::FontManager::findSystemFallbackBlock(const FontInfo& font, GlyphAtlas& atlas, const u32 codePoint)
{
    for(const PlatformBridge::Fonts::FontProperty& property : PlatformBridge::Fonts::GetFallbackFonts())
    {
        //Its ranges first, which are read once per font, so only a font that has the character is opened
        const std::vector<std::pair<u32, u32>>& ranges { PlatformBridge::Fonts::GetUnicodeRanges(property) };
        const auto range { std::ranges::upper_bound(ranges, codePoint, {}, [](const std::pair<u32, u32>& candidate) { return candidate.first; }) };

        if(ranges.begin() == range || std::prev(range)->second < codePoint)
            continue;

        GlyphBlock* block { getSystemFallbackBlock(font, atlas, property) };

        if(!block || !block->_Source || !block->_Source->HasGlyph(codePoint))
            continue;

        return block;
    }

    return nullptr;
}

RetroFuturaGUI::GlyphBlock* RetroFuturaGUI::FontManager::getSystemFallbackBlock(const FontInfo& font, GlyphAtlas& atlas, const PlatformBridge::Fonts::FontProperty& property)
{
    const std::string fontFile { property._Path + "#" + std::to_string(property._FaceIndex) };
    const auto [entry, isNew] { atlas._SystemFallbackBlocks.try_emplace(fontFile) };
    GlyphBlock& block { entry->second };

    if(!isNew)
        return &block;

    block._FontFile = fontFile;
    block._CodePointLast = _lastCodePoint;
    std::unique_ptr<IGlyphSource> source { openSource(property, font._Weight) };

    //Kept without a source when it can't be opened, so it isn't tried again
    if(!source || !source->SetPixelSize(atlas._FontSize))
        return &block;

    //Glyphs it draws are found by shaping, by their index (a bitmap font's by their character), and rendered into its own pages as they're first shown
    block._Scale = atlas._FontSize / std::max(source->GetPixelSize(), 1.0f);
    block._Source = std::move(source);
    return &block;
}

RetroFuturaGUI::GlyphBlock* RetroFuturaGUI::FontManager::getDefaultFontBlock(const FontInfo& font, GlyphAtlas& atlas)
{
    if(atlas._IsDefaultFontLookedFor)
        return atlas._FallbackBlocks.empty() ? nullptr : &atlas._FallbackBlocks.front();

    atlas._IsDefaultFontLookedFor = true;

    //The default font, else the first loaded one, in the style of the font asked for
    const std::string family { _defaultFontFamily.empty() && !_fonts.empty() ? _fonts.front()._FontProperty._Name : _defaultFontFamily };

    if(family.empty())
        return nullptr;

    const PlatformBridge::Fonts::FontProperty property { resolveFontProperty(family, font._Slant, font._Weight) };
    const std::string fontFile { property._Path + "#" + std::to_string(property._FaceIndex) };

    if(property._Path.empty())
        return nullptr;

    for(const auto& [blockKey, block] : atlas._GlyphBlocks)
    {
        if(block._FontFile == fontFile)
            return nullptr;
    }

    std::unique_ptr<IGlyphSource> source { openSource(property, font._Weight) };

    if(!source || !source->SetPixelSize(atlas._FontSize))
        return nullptr;

    //Glyphs it draws are found by shaping, by their index (a bitmap font's by their character), and rendered into its own pages as they're first shown
    const f32 scale { atlas._FontSize / std::max(source->GetPixelSize(), 1.0f) };
    atlas._FallbackBlocks.push_back(GlyphBlock
    {
        ._CodePointFirst = 0,
        ._CodePointLast = _lastCodePoint,
        ._Glyphs = {},
        ._OutlineGlyphs = {},
        ._IndexGlyphs = {},
        ._IndexOutlineGlyphs = {},
        ._ShadowGlyphs = {},
        ._InnerGlowGlyphs = {},
        ._FontFile = fontFile,
        ._Source = std::move(source),
        ._Scale = scale
    });

    return &atlas._FallbackBlocks.front();
}

const RetroFuturaGUI::Glyph* RetroFuturaGUI::FontManager::FindPlacedGlyph(const PlacedGlyph& placed)
{
    if(!placed._Block)
        return nullptr;

    GlyphBlock& block { *placed._Block };

    if(!placed._IsShaped)
        return findBlockGlyph(block, placed._CodePoint);

    const auto found { block._IndexGlyphs.find(placed._GlyphIndex) };

    if(block._IndexGlyphs.end() != found)
        return &found->second;

    if(!block._Source)
        return nullptr;

    //Rendered into the block's pages like a glyph made on first use; without a context it's asked for again next time
    const UploadContextScope context {};

    if(!context.HasContext())
        return nullptr;

    Glyph glyph;
    glyph._CodePoint = placed._CodePoint;
    GlyphBitmap bitmap {};

    if(block._Source->RenderGlyphIndex(placed._GlyphIndex, &bitmap))
        storeGlyph(block, bitmap, &glyph);

    return &block._IndexGlyphs.emplace(placed._GlyphIndex, glyph).first->second;
}

const RetroFuturaGUI::Glyph* RetroFuturaGUI::FontManager::FindPlacedGlyphOutline(const PlacedGlyph& placed, const f32 width)
{
    if(!placed._Block)
        return nullptr;

    GlyphBlock& block { *placed._Block };

    if(!placed._IsShaped)
        return findBlockGlyphOutline(block, placed._CodePoint, width);

    const u64 outlineKey { static_cast<u64>(FontSizeToKey(width)) << 32 | placed._GlyphIndex };
    const auto found { block._IndexOutlineGlyphs.find(outlineKey) };

    if(block._IndexOutlineGlyphs.end() != found)
        return &found->second;

    if(!block._Source)
        return nullptr;

    const UploadContextScope context {};

    if(!context.HasContext())
        return nullptr;

    Glyph glyph;
    glyph._CodePoint = placed._CodePoint;
    GlyphBitmap bitmap {};

    //Widened at the source's own size, as FindGlyphOutline does
    if(renderOutlineShape(*block._Source, true, placed._GlyphIndex, width / block._Scale, &bitmap))
        storeGlyph(block, bitmap, &glyph);

    return &block._IndexOutlineGlyphs.emplace(outlineKey, glyph).first->second;
}

RetroFuturaGUI::GlyphBlock* RetroFuturaGUI::FontManager::findBlock(const GlyphAtlas& atlas, const u32 codePoint)
{
    auto block { atlas._GlyphBlocks.find(blockKeyOf(codePoint)) };

    if(atlas._GlyphBlocks.end() == block)
        block = atlas._GlyphBlocks.find(_wholeFontKey);

    if(atlas._GlyphBlocks.end() == block)
        return nullptr;

    if(block->second._CodePointFirst > codePoint || block->second._CodePointLast < codePoint)
        return nullptr;

    //The atlas is the font's, and the glyphs found in it are rendered into its blocks
    return const_cast<GlyphBlock*>(&block->second);
}

bool RetroFuturaGUI::FontManager::isAttaching(const u32 codePoint)
{
    static constexpr std::array<std::pair<u32, u32>, 10> attaching
    {{
        { 0x0300, 0x036F }, //combining diacritical marks
        { 0x1AB0, 0x1AFF }, //and their extensions
        { 0x1DC0, 0x1DFF },
        { 0x200C, 0x200D }, //zero-width non-joiner and joiner
        { 0x20D0, 0x20FF }, //combining marks for symbols, the keycap among them
        { 0xFE00, 0xFE0F }, //variation selectors: text or emoji look
        { 0xFE20, 0xFE2F }, //combining half marks
        { 0x1F3FB, 0x1F3FF }, //skin tones
        { 0xE0020, 0xE007F }, //tags, which spell out subdivision flags
        { 0xE0100, 0xE01EF } //more variation selectors
    }};

    return std::ranges::any_of(attaching, [codePoint](const std::pair<u32, u32>& range) { return range.first <= codePoint && range.second >= codePoint; });
}

bool RetroFuturaGUI::FontManager::isEmojiPresentation(const u32 codePoint)
{
    //Emoji_Presentation from Unicode 18.0's emoji-data.txt, neighbouring ranges merged
    static constexpr std::array<std::pair<u32, u32>, 80> emoji
    {{
        { 0x231A, 0x231B },
        { 0x23E9, 0x23EC },
        { 0x23F0, 0x23F0 },
        { 0x23F3, 0x23F3 },
        { 0x25FD, 0x25FE },
        { 0x2614, 0x2615 },
        { 0x2648, 0x2653 },
        { 0x267F, 0x267F },
        { 0x2693, 0x2693 },
        { 0x26A1, 0x26A1 },
        { 0x26AA, 0x26AB },
        { 0x26BD, 0x26BE },
        { 0x26C4, 0x26C5 },
        { 0x26CE, 0x26CE },
        { 0x26D4, 0x26D4 },
        { 0x26EA, 0x26EA },
        { 0x26F2, 0x26F3 },
        { 0x26F5, 0x26F5 },
        { 0x26FA, 0x26FA },
        { 0x26FD, 0x26FD },
        { 0x2705, 0x2705 },
        { 0x270A, 0x270B },
        { 0x2728, 0x2728 },
        { 0x274C, 0x274C },
        { 0x274E, 0x274E },
        { 0x2753, 0x2755 },
        { 0x2757, 0x2757 },
        { 0x2795, 0x2797 },
        { 0x27B0, 0x27B0 },
        { 0x27BF, 0x27BF },
        { 0x2B1B, 0x2B1C },
        { 0x2B50, 0x2B50 },
        { 0x2B55, 0x2B55 },
        { 0x1F004, 0x1F004 },
        { 0x1F0CF, 0x1F0CF },
        { 0x1F18E, 0x1F18E },
        { 0x1F191, 0x1F19A },
        { 0x1F1E6, 0x1F1FF },
        { 0x1F201, 0x1F201 },
        { 0x1F21A, 0x1F21A },
        { 0x1F22F, 0x1F22F },
        { 0x1F232, 0x1F236 },
        { 0x1F238, 0x1F23A },
        { 0x1F250, 0x1F251 },
        { 0x1F300, 0x1F320 },
        { 0x1F32D, 0x1F335 },
        { 0x1F337, 0x1F37C },
        { 0x1F37E, 0x1F393 },
        { 0x1F3A0, 0x1F3CA },
        { 0x1F3CF, 0x1F3D3 },
        { 0x1F3E0, 0x1F3F0 },
        { 0x1F3F4, 0x1F3F4 },
        { 0x1F3F8, 0x1F43E },
        { 0x1F440, 0x1F440 },
        { 0x1F442, 0x1F4FC },
        { 0x1F4FF, 0x1F53D },
        { 0x1F54B, 0x1F54E },
        { 0x1F550, 0x1F567 },
        { 0x1F57A, 0x1F57A },
        { 0x1F595, 0x1F596 },
        { 0x1F5A4, 0x1F5A4 },
        { 0x1F5FB, 0x1F64F },
        { 0x1F680, 0x1F6C5 },
        { 0x1F6CC, 0x1F6CC },
        { 0x1F6D0, 0x1F6D2 },
        { 0x1F6D5, 0x1F6D9 },
        { 0x1F6DC, 0x1F6DF },
        { 0x1F6EB, 0x1F6EC },
        { 0x1F6F4, 0x1F6FC },
        { 0x1F7E0, 0x1F7EB },
        { 0x1F7F0, 0x1F7F0 },
        { 0x1F90C, 0x1F93A },
        { 0x1F93C, 0x1F945 },
        { 0x1F947, 0x1F9FF },
        { 0x1FA70, 0x1FA7C },
        { 0x1FA80, 0x1FAC6 },
        { 0x1FAC8, 0x1FAC8 },
        { 0x1FACC, 0x1FADD },
        { 0x1FADF, 0x1FAEB },
        { 0x1FAEF, 0x1FAFA }
    }};

    const auto found { std::ranges::upper_bound(emoji, codePoint, {}, &std::pair<u32, u32>::first) };

    if(emoji.begin() == found)
        return false;

    return std::prev(found)->second >= codePoint;
}

const RetroFuturaGUI::Glyph* RetroFuturaGUI::FontManager::FindPlacedGlyphShadow(const PlacedGlyph& placed, const f32 blur, const f32 outlineWidth)
{
    if(!placed._Block)
        return nullptr;

    GlyphBlock& block { *placed._Block };
    const u64 key { shadowGlyphKey(placed, blur, outlineWidth) };
    const auto found { block._ShadowGlyphs.find(key) };

    if(block._ShadowGlyphs.end() != found)
        return &found->second;

    if(!block._Source)
        return nullptr;

    const UploadContextScope context {};

    if(!context.HasContext())
        return nullptr;

    Glyph glyph;
    glyph._CodePoint = placed._CodePoint;
    GlyphBitmap bitmap {};

    //At the source's own size, like an outline, so the outline and the blur are as asked once scaled to the font's size. Kept
    //when it fails too, so it isn't tried again
    if(renderShadowShape(block, placed, outlineWidth / block._Scale, &bitmap))
    {
        castShadow(blur / block._Scale, &bitmap);
        storeGlyph(block, bitmap, &glyph);
    }

    return &block._ShadowGlyphs.emplace(key, glyph).first->second;
}

u64 RetroFuturaGUI::FontManager::shadowGlyphKey(const PlacedGlyph& placed, const f32 blur, const f32 outlineWidth)
{
    const u64
        isShaped { placed._IsShaped ? 1ull : 0ull },
        blurKey { static_cast<u64>(std::clamp(std::lround(blur * 16.0f), 0l, 0x7FFFl)) },
        outlineKey { static_cast<u64>(std::clamp(std::lround(outlineWidth * 16.0f), 0l, 0xFFFFl)) },
        glyphKey { placed._IsShaped ? placed._GlyphIndex : placed._CodePoint };

    return isShaped << 63 | blurKey << 48 | outlineKey << 32 | glyphKey;
}

bool RetroFuturaGUI::FontManager::renderShadowShape(GlyphBlock& block, const PlacedGlyph& placed, const f32 outlineWidth, GlyphBitmap* bitmap)
{
    if(!block._Source)
        return false;

    const u32 glyph { placed._IsShaped ? placed._GlyphIndex : placed._CodePoint };

    if(0.0f < outlineWidth)
        return renderOutlineShape(*block._Source, placed._IsShaped, glyph, outlineWidth, bitmap);

    return placed._IsShaped ? block._Source->RenderGlyphIndex(glyph, bitmap) : block._Source->RenderGlyph(glyph, bitmap);
}

bool RetroFuturaGUI::FontManager::renderOutlineShape(IGlyphSource& source, const bool isShaped, const u32 glyph, const f32 width, GlyphBitmap* bitmap)
{
    if(isShaped ? source.RenderGlyphIndexOutline(glyph, width, bitmap) : source.RenderGlyphOutline(glyph, width, bitmap))
        return true;

    //A glyph with no shape to stroke, a color emoji's or a bitmap font's, grows its coverage instead
    if(!(isShaped ? source.RenderGlyphIndex(glyph, bitmap) : source.RenderGlyph(glyph, bitmap)))
        return false;

    growCoverage(width, bitmap);
    return true;
}

void RetroFuturaGUI::FontManager::growCoverage(const f32 width, GlyphBitmap* bitmap)
{
    if(!bitmap)
        return;

    toCoverage(bitmap); //a color glyph's outline follows its alpha

    if(0.0f >= width || 0 == bitmap->_Width || 0 == bitmap->_Height)
        return;

    //The bitmap grows by the width and a pixel to smooth over on every side
    const i32 reach { static_cast<i32>(std::ceil(width)) + 1 };
    const i32
        width0 { static_cast<i32>(bitmap->_Width) },
        height0 { static_cast<i32>(bitmap->_Height) },
        grownWidth { width0 + reach * 2 },
        grownHeight { height0 + reach * 2 };
    const auto at = [grownWidth](const i32 x, const i32 y) { return static_cast<uSize>(y) * static_cast<uSize>(grownWidth) + static_cast<uSize>(x); };

    //Every pixel's squared distance to the nearest one at least half covered, in two passes of a one-dimensional
    //distance transform (Felzenszwalb and Huttenlocher), down the columns, then along the rows
    constexpr f32 Far { 1e20f };
    std::vector<f32> distances(static_cast<uSize>(grownWidth) * static_cast<uSize>(grownHeight), Far);

    for(i32 y { 0 }; y < height0; ++y)
        for(i32 x { 0 }; x < width0; ++x)
            if(128 <= bitmap->_Pixels[static_cast<uSize>(y) * bitmap->_Width + static_cast<uSize>(x)])
                distances[at(x + reach, y + reach)] = 0.0f;

    const uSize longest { static_cast<uSize>(std::max(grownWidth, grownHeight)) };
    std::vector<f32> line(longest), transformed(longest), boundaries(longest + 1);
    std::vector<i32> parabolas(longest);

    const auto transform = [&](const i32 count)
    {
        i32 last { 0 };
        parabolas[0] = 0;
        boundaries[0] = -Far;
        boundaries[1] = Far;

        const auto intersection = [&line](const i32 q, const i32 p)
        {
            return ((line[static_cast<uSize>(q)] + static_cast<f32>(q * q)) - (line[static_cast<uSize>(p)] + static_cast<f32>(p * p))) / static_cast<f32>(2 * q - 2 * p);
        };

        for(i32 pixel { 1 }; pixel < count; ++pixel)
        {
            f32 crossing { intersection(pixel, parabolas[static_cast<uSize>(last)]) };

            while(crossing <= boundaries[static_cast<uSize>(last)])
            {
                --last;
                crossing = intersection(pixel, parabolas[static_cast<uSize>(last)]);
            }

            ++last;
            parabolas[static_cast<uSize>(last)] = pixel;
            boundaries[static_cast<uSize>(last)] = crossing;
            boundaries[static_cast<uSize>(last) + 1] = Far;
        }

        last = 0;

        for(i32 pixel { 0 }; pixel < count; ++pixel)
        {
            while(boundaries[static_cast<uSize>(last) + 1] < static_cast<f32>(pixel))
                ++last;

            const i32 nearest { parabolas[static_cast<uSize>(last)] };
            transformed[static_cast<uSize>(pixel)] = static_cast<f32>((pixel - nearest) * (pixel - nearest)) + line[static_cast<uSize>(nearest)];
        }
    };

    for(i32 x { 0 }; x < grownWidth; ++x)
    {
        for(i32 y { 0 }; y < grownHeight; ++y)
            line[static_cast<uSize>(y)] = distances[at(x, y)];

        transform(grownHeight);

        for(i32 y { 0 }; y < grownHeight; ++y)
            distances[at(x, y)] = transformed[static_cast<uSize>(y)];
    }

    for(i32 y { 0 }; y < grownHeight; ++y)
    {
        for(i32 x { 0 }; x < grownWidth; ++x)
            line[static_cast<uSize>(x)] = distances[at(x, y)];

        transform(grownWidth);

        for(i32 x { 0 }; x < grownWidth; ++x)
            distances[at(x, y)] = transformed[static_cast<uSize>(x)];
    }

    //Full within the width of the glyph, fading over the pixel past it. The glyph's own soft edge stays where it is wider
    std::vector<u8> grown(distances.size());

    for(i32 y { 0 }; y < grownHeight; ++y)
    {
        for(i32 x { 0 }; x < grownWidth; ++x)
        {
            const bool isInside { reach <= x && x < reach + width0 && reach <= y && y < reach + height0 };
            const f32 
                reached { std::clamp(width + 0.5f - std::sqrt(distances[at(x, y)]), 0.0f, 1.0f) },
                own { isInside ? static_cast<f32>(bitmap->_Pixels[static_cast<uSize>(y - reach) * bitmap->_Width + static_cast<uSize>(x - reach)]) / 255.0f : 0.0f };
            grown[at(x, y)] = static_cast<u8>(std::lround(std::max(reached, own) * 255.0f));
        }
    }

    bitmap->_Pixels = std::move(grown);
    bitmap->_Width = static_cast<u32>(grownWidth);
    bitmap->_Height = static_cast<u32>(grownHeight);
    bitmap->_BearingX -= reach;
    bitmap->_BearingY += reach;
}

void RetroFuturaGUI::FontManager::castShadow(const f32 blur, GlyphBitmap* bitmap)
{
    if(!bitmap)
        return;

    toCoverage(bitmap); //a color glyph casts its shadow by its alpha

    if(0.0f >= blur || 0 == bitmap->_Width || 0 == bitmap->_Height)
        return;

    //A Gaussian reaching two spreads to each side fades an edge over the whole blur, as the rectangles' shadows do. The
    //bitmap grows by that reach, so nothing of the fade is cut off
    const f32 spread { blur * 0.25f };
    const i32 reach { static_cast<i32>(std::ceil(spread * 2.0f)) };
    const std::vector<f32> blurred { blurCoverage(*bitmap, spread, reach) };
    bitmap->_Pixels.resize(blurred.size());

    for(uSize pixel { 0 }; pixel < blurred.size(); ++pixel)
        bitmap->_Pixels[pixel] = static_cast<u8>(std::lround(std::clamp(blurred[pixel], 0.0f, 1.0f) * 255.0f));

    bitmap->_Width += static_cast<u32>(reach) * 2;
    bitmap->_Height += static_cast<u32>(reach) * 2;
    bitmap->_BearingX -= reach;
    bitmap->_BearingY += reach;
}

const RetroFuturaGUI::Glyph* RetroFuturaGUI::FontManager::FindPlacedGlyphInnerGlow(const PlacedGlyph& placed, const f32 width, const Vector2& offset)
{
    if(!placed._Block)
        return nullptr;

    GlyphBlock& block { *placed._Block };

    //At the source's own size, so the width and the offset are as asked once scaled to the font's size
    const IntVector2 sourceOffset { (offset / block._Scale).GetRounded() };
    const u64 key { innerGlowGlyphKey(placed, width, sourceOffset) };
    const auto found { block._InnerGlowGlyphs.find(key) };

    if(block._InnerGlowGlyphs.end() != found)
        return &found->second;

    if(!block._Source)
        return nullptr;

    const UploadContextScope context {};

    if(!context.HasContext())
        return nullptr;

    Glyph glyph;
    glyph._CodePoint = placed._CodePoint;
    GlyphBitmap bitmap {};

    //Kept when it fails too, so it isn't tried again.
    if(renderShadowShape(block, placed, 0.0f, &bitmap))
    {
        castInnerGlow(width / block._Scale, sourceOffset, &bitmap);
        storeGlyph(block, bitmap, &glyph);
    }

    return &block._InnerGlowGlyphs.emplace(key, glyph).first->second;
}

u64 RetroFuturaGUI::FontManager::innerGlowGlyphKey(const PlacedGlyph& placed, const f32 width, const IntVector2& offset)
{
    const u64
        isShaped { placed._IsShaped ? 1ull : 0ull },
        widthKey { static_cast<u64>(std::clamp(std::lround(width * 16.0f), 0l, 0x1FFFl)) },
        offsetXKey { static_cast<u64>(std::clamp(offset._X, -255, 255) + 256) },
        offsetYKey { static_cast<u64>(std::clamp(offset._Y, -255, 255) + 256) },
        glyphKey { placed._IsShaped ? placed._GlyphIndex : placed._CodePoint };

    return isShaped << 63 | widthKey << 50 | offsetXKey << 41 | offsetYKey << 32 | glyphKey;
}

void RetroFuturaGUI::FontManager::castInnerGlow(const f32 width, const IntVector2& offset, GlyphBitmap* bitmap)
{
    if(!bitmap)
        return;

    toCoverage(bitmap); //a color glyph glows inside its alpha.

    if(0 == bitmap->_Width || 0 == bitmap->_Height)
        return;

    if(0.0f >= width)
    {
        std::ranges::fill(bitmap->_Pixels, u8 { 0 });
        return;
    }

    //The blurred glyph is a half at its edges and rises to whole within two spreads inside, so twice what it lacks of whole
    //is full at the edge and gone at the width. Read where the moved edges lie, and nothing beyond the blur
    const f32 spread { width * 0.5f };
    const i32
        reach { static_cast<i32>(std::ceil(spread * 2.0f)) },
        glyphWidth { static_cast<i32>(bitmap->_Width) },
        glyphHeight { static_cast<i32>(bitmap->_Height) },
        grownWidth { glyphWidth + reach * 2 },
        grownHeight { glyphHeight + reach * 2 };
    const std::vector<f32> blurred { blurCoverage(*bitmap, spread, reach) };

    for(i32 y { 0 }; y < glyphHeight; ++y)
        for(i32 x { 0 }; x < glyphWidth; ++x)
        {
            u8& pixel { bitmap->_Pixels[static_cast<uSize>(y) * glyphWidth + x] };

            if(0 == pixel)
                continue;

            //Rows run down, the offset up
            const i32
                sourceX { x - offset._X + reach },
                sourceY { y + offset._Y + reach };
            const bool isInside { 0 <= sourceX && grownWidth > sourceX && 0 <= sourceY && grownHeight > sourceY };
            const f32
                inside { isInside ? blurred[static_cast<uSize>(sourceY) * grownWidth + sourceX] : 0.0f },
                light { std::clamp((1.0f - inside) * 2.0f, 0.0f, 1.0f) };

            pixel = static_cast<u8>(std::lround(pixel * light));
        }
}

void RetroFuturaGUI::FontManager::toCoverage(GlyphBitmap* bitmap)
{
    if(!bitmap)
        return;

    if(GlyphPixelFormat::Color != bitmap->_Format)
        return;

    const uSize pixelCount { static_cast<uSize>(bitmap->_Width) * bitmap->_Height };
    std::vector<u8> coverage(pixelCount);

    for(uSize pixel { 0 }; pixel < pixelCount; ++pixel)
        coverage[pixel] = bitmap->_Pixels[pixel * 4 + 3];

    bitmap->_Pixels = std::move(coverage);
    bitmap->_Format = GlyphPixelFormat::Coverage;
}

std::vector<f32> RetroFuturaGUI::FontManager::blurCoverage(const GlyphBitmap& bitmap, const f32 spread, const i32 reach)
{
    std::vector<f32> weights(static_cast<uSize>(reach) * 2 + 1);
    f32 weightSum { 0.0f };

    for(i32 offset { -reach }; offset <= reach; ++offset)
    {
        const f32 weight { std::exp(-static_cast<f32>(offset * offset) / (2.0f * spread * spread)) };
        weights[static_cast<uSize>(offset + reach)] = weight;
        weightSum += weight;
    }

    for(f32& weight : weights)
        weight /= weightSum;

    const i32
        width { static_cast<i32>(bitmap._Width) },
        height { static_cast<i32>(bitmap._Height) },
        grownWidth { width + reach * 2 },
        grownHeight { height + reach * 2 };
    std::vector<f32>
        rows(static_cast<uSize>(grownWidth) * height, 0.0f),
        columns(static_cast<uSize>(grownWidth) * grownHeight, 0.0f);

    //Across first, into the grown width, then down, into the grown height.
    for(i32 y { 0 }; y < height; ++y)
        for(i32 x { 0 }; x < width; ++x)
        {
            const f32 value { bitmap._Pixels[static_cast<uSize>(y) * width + x] / 255.0f };

            if(0.0f == value)
                continue;

            for(i32 offset { -reach }; offset <= reach; ++offset)
                rows[static_cast<uSize>(y) * grownWidth + x + reach + offset] += value * weights[static_cast<uSize>(offset + reach)];
        }

    for(i32 y { 0 }; y < height; ++y)
        for(i32 x { 0 }; x < grownWidth; ++x)
        {
            const f32 value { rows[static_cast<uSize>(y) * grownWidth + x] };

            if(0.0f == value)
                continue;

            for(i32 offset { -reach }; offset <= reach; ++offset)
                columns[static_cast<uSize>(y + reach + offset) * grownWidth + x] += value * weights[static_cast<uSize>(offset + reach)];
        }

    return columns;
}
