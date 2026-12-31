#include "ResourceManager.hpp"
#include "EmbeddedFiles.hpp"
#include "GxDraw.hpp"
#include "Polygonomicon/Format.hpp"
#include <algorithm>
#include <filesystem>
#include <print>

//The icons built into the library. tools/icon_masks makes them from the SVGs in Resources/Images
std::unique_ptr<RetroFuturaGUI::SvgTexture> RetroFuturaGUI::ResourceManager::CreateCheckmarkIcon(Projection* projection)
{
    alignas(32) static constexpr u8 picture[]
    {
#embed "../Libogc/Icons/checkmark.gx"
    };

    return std::make_unique<SvgTexture>(std::string_view(reinterpret_cast<const char*>(picture), sizeof(picture)), "checkmark.svg", true, projection);
}

std::unique_ptr<RetroFuturaGUI::SvgTexture> RetroFuturaGUI::ResourceManager::CreateDropDownArrowIcon(Projection* projection)
{
    alignas(32) static constexpr u8 picture[]
    {
#embed "../Libogc/Icons/DropDownArrow.gx"
    };

    return std::make_unique<SvgTexture>(std::string_view(reinterpret_cast<const char*>(picture), sizeof(picture)), "DropDownArrow.svg", true, projection);
}

std::unique_ptr<RetroFuturaGUI::SvgTexture> RetroFuturaGUI::ResourceManager::CreateCloseIcon(Projection* projection)
{
    alignas(32) static constexpr u8 picture[]
    {
#embed "../Libogc/Icons/CloseIcon.gx"
    };

    return std::make_unique<SvgTexture>(std::string_view(reinterpret_cast<const char*>(picture), sizeof(picture)), "CloseIcon.svg", true, projection);
}

std::unique_ptr<RetroFuturaGUI::SvgTexture> RetroFuturaGUI::ResourceManager::CreateScrollArrowIcon(Projection* projection)
{
    alignas(32) static constexpr u8 picture[]
    {
#embed "../Libogc/Icons/ScrollArrow.gx"
    };

    return std::make_unique<SvgTexture>(std::string_view(reinterpret_cast<const char*>(picture), sizeof(picture)), "ScrollArrow.svg", true, projection);
}

//Other SVGs aren't shown, to save the console the work
std::unique_ptr<RetroFuturaGUI::SvgTexture> RetroFuturaGUI::ResourceManager::CreateSvgTexture(std::string_view, Projection*, const IntVector2)
{
    return nullptr;
}

//Roux converts the models named in .bechaml and builds them into the program under their source files' names. GX draws them from there
std::optional<RetroFuturaGUI::ResourceManager::PreparedModel> RetroFuturaGUI::ResourceManager::prepareModel(std::string_view path, const bool)
{
    const std::span<const u8> file { EmbeddedFiles::GetBytes(path) };
    Polygonomicon::ModelView view {};

    if(!view.Open(file.data(), file.size()) || Polygonomicon::Target::Gx != view.GetTarget())
    {
        std::println("Error loading model: {}", path);
        return std::nullopt;
    }

    const auto toVector = [](const std::array<f32, 3>& numbers) { return Vector3(numbers[0], numbers[1], numbers[2]); };
    PreparedModel model {};
    model._Meshes.reserve(view.GetMeshCount());

    for(u32 index { 0 }; index < view.GetMeshCount(); ++index)
    {
        const Polygonomicon::MeshView mesh { view.GetMesh(index) };

        if(GxDraw::_GeometryFormat != mesh._VertexFormat)
        {
            std::println("Error loading model: {} was converted for another program", path);
            return std::nullopt;
        }

        PreparedMesh& prepared
        {
            model._Meshes.emplace_back(PreparedMesh
            {
                ._Name = std::string(mesh._Name),
                ._ObjectName = std::string(mesh._ObjectName),
                ._Color = Vector4(mesh._Color[0], mesh._Color[1], mesh._Color[2], mesh._Color[3]) / 255.0f,
                ._Geometry = GxGeometry
                {
                    ._Positions = mesh._Positions,
                    ._Places = mesh._Places,
                    ._DrawData = mesh._DrawData,
                    ._PlaceFractionBits = static_cast<u8>(mesh._PlaceFractionBits),
                    ._DrawDataSize = mesh._DrawDataSize,
                    ._Middle = toVector(view.GetMiddle()),
                    ._Scale = toVector(view.GetScale())
                },
                ._BoundsMin = toVector(mesh._Least),
                ._BoundsMax = toVector(mesh._Most)
            })
        };

        if(mesh._PictureName.empty())
            continue;

        std::string picturePath { getPicturePath(path, mesh._PictureName) };

        if(EmbeddedFiles::GetBytes(picturePath).empty())
            continue; //Roux warned that it's missing. The mesh shows its material's color

        if(model._TexturePaths.end() == std::ranges::find(model._TexturePaths, picturePath))
            model._TexturePaths.push_back(picturePath);

        prepared._TexturePaths.push_back(std::move(picturePath));
    }

    return model;
}

std::string RetroFuturaGUI::ResourceManager::getPicturePath(std::string_view modelPath, std::string_view pictureName)
{
    const std::filesystem::path
        model { std::filesystem::path(modelPath).lexically_normal() },
        picture { (model.parent_path() / pictureName).lexically_normal() };

    //The name comes out of a file, so it mustn't lead out of the asset folder the model lies in
    if(model.empty() || picture.empty() || *model.begin() != *picture.begin())
        return {};

    return picture.generic_string() + ".model";
}

RetroFuturaGUI::Mesh RetroFuturaGUI::ResourceManager::makeMesh(PreparedMesh&& mesh, std::vector<MeshTexture> textures)
{
    return Mesh(mesh._Name, mesh._ObjectName, mesh._Geometry, mesh._BoundsMin, mesh._BoundsMax, std::move(textures), mesh._Color);
}