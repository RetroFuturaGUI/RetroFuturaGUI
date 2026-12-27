#include "ITexture.hpp"
#include "GlApi.hpp"

void RetroFuturaGUI::ITexture::Bind(const u32 unit) const
{
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, _id);
}

void RetroFuturaGUI::ITexture::deleteTexture()
{
    glDeleteTextures(1, &_id); //0 is ignored
    _id = 0;
}