#include "TextureSizes.hpp"
#include "GxTextures.hpp"

RetroFuturaGUI::IntVector2 RetroFuturaGUI::TextureSizes::Get(const GLuint texture)
{
    return GxTextures::GetSize(texture);
}