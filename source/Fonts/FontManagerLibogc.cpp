#include "FontManager.hpp"
#include "GxDraw.hpp"

void RetroFuturaGUI::FontManager::flushUploads()
{
    //WriteCoverageTexture has flushed the glyphs into the memory GX reads
}

u32 RetroFuturaGUI::FontManager::createPageTexture(const u32 side, const GlyphPixelFormat format, const GlyphFilter filter)
{
    if(GlyphPixelFormat::Color == format)
        return 0; //no font on the console has color glyphs

    return GxDraw::CreateCoverageTexture(side, side, GlyphFilter::Nearest != filter);
}

void RetroFuturaGUI::FontManager::uploadGlyph(const GlyphSlot& slot, const GlyphBitmap& bitmap)
{
    if(GlyphPixelFormat::Color == bitmap._Format)
        return;

    GxDraw::WriteCoverageTexture(slot._TextureID, slot._X, slot._Y, bitmap._Width, bitmap._Height, bitmap._Pixels);
}
