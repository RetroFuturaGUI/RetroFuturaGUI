#include "ResourceManager.hpp"
#include "SceneLoader.hpp"
#include <functional>

RetroFuturaGUI::Texture* RetroFuturaGUI::ResourceManager::GetTexture(std::string_view path)
{
    SceneLoader::recordAsset(path); //a texture handed out again counts for the scene asking too
    return findOrLoadTexture(path);
}

u32 RetroFuturaGUI::ResourceManager::GetTextureID(std::string_view path)
{
    const Texture* texture { GetTexture(path) };

    if(!texture)
        return 0;

    return texture->GetID();
}

bool RetroFuturaGUI::ResourceManager::IsLoaded(std::string_view path)
{
    const uSize hash { hashPath(path) };
    return _textures.contains(hash) || _svgSources.contains(hash) || _models.contains(hash);
}

void RetroFuturaGUI::ResourceManager::Free(std::string_view path)
{
    const uSize hash { hashPath(path) };
    _textures.erase(hash);
    _svgSources.erase(hash);
    _models.erase(hash);
}

void RetroFuturaGUI::ResourceManager::Release()
{
    _models.clear();
    _textures.clear();
    _svgSources.clear();
}

uSize RetroFuturaGUI::ResourceManager::hashPath(std::string_view path)
{
    return std::hash<std::string_view>{}(path);
}

RetroFuturaGUI::Texture* RetroFuturaGUI::ResourceManager::findOrLoadTexture(std::string_view path)
{
    const uSize hash { hashPath(path) };
    auto found { _textures.find(hash) };

    if(_textures.end() != found)
        return found->second.get();

    SceneLoader::finishPreparing(path); //decoded on a loading thread already, perhaps
    found = _textures.find(hash);

    if(_textures.end() != found)
        return found->second.get();

    return _textures.emplace(hash, std::make_unique<Texture>(path, true)).first->second.get();
}

void RetroFuturaGUI::ResourceManager::adoptTexture(std::string_view path, DecodedImage&& image)
{
    const uSize hash { hashPath(path) };

    if(_textures.contains(hash))
        return;

    _textures.emplace(hash, std::make_unique<Texture>(std::move(image)));
}

void RetroFuturaGUI::ResourceManager::adoptSvgSource(std::string_view path, std::string&& text)
{
    _svgSources.try_emplace(hashPath(path), std::move(text));
}

