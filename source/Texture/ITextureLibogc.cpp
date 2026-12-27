#include "ITexture.hpp"
#include "GxTextures.hpp"

//GxDraw binds the textures it draws, so there is no Bind here
void RetroFuturaGUI::ITexture::deleteTexture()
{
    GxTextures::Delete(_id);
    _id = 0;
}