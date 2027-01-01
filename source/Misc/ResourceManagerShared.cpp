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

std::vector<RetroFuturaGUI::Mesh>* RetroFuturaGUI::ResourceManager::GetModel(std::string_view path)
{
    LoadedModel* model { findOrLoadModel(path) };

    if(!model)
        return nullptr;

    recordModel(path, *model);
    return &model->_Meshes;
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

RetroFuturaGUI::ResourceManager::LoadedModel* RetroFuturaGUI::ResourceManager::findOrLoadModel(std::string_view path)
{
    const uSize hash { hashPath(path) };
    auto found { _models.find(hash) };

    if(_models.end() != found)
        return found->second.get();

    SceneLoader::finishPreparing(path); //read on a loading thread already, mayhaps
    found = _models.find(hash);

    if(_models.end() != found)
        return found->second.get();

    std::optional<PreparedModel> prepared { prepareModel(path, false) };

    if(!prepared)
        return nullptr;

    return adoptModel(path, std::move(*prepared));
}

void RetroFuturaGUI::ResourceManager::recordModel(std::string_view path, const LoadedModel& model)
{
    SceneLoader::recordAsset(path);

    //Its textures count for the scene asking as well, or a scene closing would free them under this one
    for(const std::string& texturePath : model._TexturePaths)
        SceneLoader::recordAsset(texturePath);
}

RetroFuturaGUI::ResourceManager::LoadedModel* RetroFuturaGUI::ResourceManager::adoptModel(std::string_view path, PreparedModel&& prepared)
{
    const uSize hash { hashPath(path) };
    const auto found { _models.find(hash) };

    if(_models.end() != found)
        return found->second.get();

    return _models.emplace(hash, uploadModel(std::move(prepared))).first->second.get();
}

std::unique_ptr<RetroFuturaGUI::ResourceManager::LoadedModel> RetroFuturaGUI::ResourceManager::uploadModel(PreparedModel&& prepared)
{
    for(auto& [texturePath, image] : prepared._Images)
        adoptTexture(texturePath, std::move(image));

    std::unique_ptr<LoadedModel> model { std::make_unique<LoadedModel>() };
    model->_TexturePaths = std::move(prepared._TexturePaths);
    model->_Meshes.reserve(prepared._Meshes.size());

#if defined(RFG_RENDERER_LIBOGC)
    model->_Memory = std::move(prepared._Memory);
#endif

    for(PreparedMesh& mesh : prepared._Meshes)
    {
        std::vector<MeshTexture> textures;

        for(std::string& texturePath : mesh._TexturePaths)
        {
            Texture* texture { findOrLoadTexture(texturePath) }; //loaded once, however many meshes and models use it
            textures.push_back(MeshTexture { ._Texture = texture, ._Type = "texture_diffuse", ._Path = std::move(texturePath) });
        }

        model->_Meshes.push_back(makeMesh(std::move(mesh), std::move(textures)));
    }

    return model;
}