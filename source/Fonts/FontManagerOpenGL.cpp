#include "FontManager.hpp"
#include "GlApi.hpp"
#include "TextureSizes.hpp"

void RetroFuturaGUI::FontManager::flushUploads()
{
    glFlush();
}

RetroFuturaGUI::FontManager::UploadState RetroFuturaGUI::FontManager::beginUpload()
{
    UploadState state { ._Alignment = 4, ._RowLength = 0, ._Texture = 0 };
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &state._Alignment);
    glGetIntegerv(GL_UNPACK_ROW_LENGTH, &state._RowLength);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &state._Texture);

    //Rows of single bytes, as long as the glyph is wide; a video upload may have left a longer row length set
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    return state;
}

void RetroFuturaGUI::FontManager::endUpload(const UploadState& state)
{
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(state._Texture));
    glPixelStorei(GL_UNPACK_ALIGNMENT, state._Alignment);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, state._RowLength);
}

void RetroFuturaGUI::FontManager::uploadGlyph(const GlyphSlot& slot, const GlyphBitmap& bitmap)
{
    const UploadState state { beginUpload() };
    glBindTexture(GL_TEXTURE_2D, slot._TextureID);
    glTexSubImage2D(GL_TEXTURE_2D, 0, static_cast<GLint>(slot._X), static_cast<GLint>(slot._Y), static_cast<GLsizei>(bitmap._Width), static_cast<GLsizei>(bitmap._Height),
        GlyphPixelFormat::Color == bitmap._Format ? GL_RGBA : GL_RED, GL_UNSIGNED_BYTE, bitmap._Pixels.data());
    endUpload(state);
}

u32 RetroFuturaGUI::FontManager::createPageTexture(const u32 side, const GlyphPixelFormat format, const GlyphFilter filter)
{
    const bool isColor { GlyphPixelFormat::Color == format };
    const GLint filtering { GlyphFilter::Nearest == filter ? GL_NEAREST : GL_LINEAR };

    //Cleared, so the pixel left between glyphs stays empty. Shelves start a pixel in from the top and the left edge too:
    //at the edge itself, filtering would repeat a glyph's own first row or column, and it would look different there.
    const std::vector<u8> cleared(static_cast<uSize>(side) * side * (isColor ? 4 : 1));
    u32 textureID { 0 };
    glGenTextures(1, &textureID);
    const UploadState state { beginUpload() };
    glBindTexture(GL_TEXTURE_2D, textureID);
    TextureSizes::Upload(isColor ? GL_RGBA8 : GL_R8, static_cast<GLsizei>(side), static_cast<GLsizei>(side), isColor ? GL_RGBA : GL_RED, GL_UNSIGNED_BYTE, cleared.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filtering);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filtering);
    endUpload(state);
    return textureID;
}
