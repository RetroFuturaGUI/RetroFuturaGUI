#include "Texture.hpp"
#include "EmbeddedFiles.hpp"
#include "GxTextures.hpp"
#include <algorithm>

std::optional<RetroFuturaGUI::DecodedImage> RetroFuturaGUI::Texture::findConverted(const std::filesystem::path& path)
{
    const std::span<const u8> file { EmbeddedFiles::GetBytes(path.native()) };

    if(!GxTextures::IsConverted(file))
        return std::nullopt;

    const IntVector2 size { GxTextures::GetConvertedSize(file) };
    return DecodedImage { ._Resolution = size, ._SourceResolution = size, ._IsFlipped = true, ._Converted = file };
}

//The console shows no SVGs to save its processor the work
std::optional<RetroFuturaGUI::DecodedImage> RetroFuturaGUI::Texture::decodeSvg(std::span<const u8>, const bool, const i32)
{
    return std::nullopt;
}

void RetroFuturaGUI::Texture::uploadToGPU()
{
    if(!_converted.empty())
    {
        _id = GxTextures::CreateConverted(_converted);
        return;
    }

    if(_texture.empty())
        return;

    DecodedImage image { ._Pixels = std::move(_texture), ._Resolution = _resolution };
    _texture = {};
    ShrinkToFit(image, static_cast<i32>(GxTextures::_MaxSide));
    _id = GxTextures::CreatePicture(image._Pixels, image._Resolution, _resolution);
}