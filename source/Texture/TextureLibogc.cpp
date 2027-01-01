#include "Texture.hpp"
#include "AssetFiles.hpp"
#include "GxTextures.hpp"
#include <algorithm>
#include <print>

std::optional<RetroFuturaGUI::DecodedImage> RetroFuturaGUI::Texture::findConverted(const std::filesystem::path& path)
{
    LoadedFile file { AssetFiles::Load(path.native(), ".gx") };

    if(!GxTextures::IsConverted(file._Bytes))
        return std::nullopt;

    const IntVector2 size { GxTextures::GetConvertedSize(file._Bytes) };
    return DecodedImage { ._Resolution = size, ._SourceResolution = size, ._IsFlipped = true, ._Converted = std::move(file) };
}

//The console shows no SVGs to save its processor the work
std::optional<RetroFuturaGUI::DecodedImage> RetroFuturaGUI::Texture::decodeSvg(std::span<const u8>, const bool, const i32)
{
    return std::nullopt;
}

void RetroFuturaGUI::Texture::uploadToGPU()
{
    if(!_converted._Bytes.empty())
    {
        _id = GxTextures::CreateConverted(std::move(_converted));
        _converted = {};

        if(0 == _id)
            std::println("Error loading image: a converted picture is damaged {}", _path);

        return;
    }

    if(_texture.empty())
        return;

    DecodedImage image { ._Pixels = std::move(_texture), ._Resolution = _resolution };
    _texture = {};
    ShrinkToFit(image, static_cast<i32>(GxTextures::_MaxSide));
    _id = GxTextures::CreatePicture(image._Pixels, image._Resolution, _resolution);
}