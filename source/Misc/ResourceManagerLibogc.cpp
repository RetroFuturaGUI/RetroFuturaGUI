#include "ResourceManager.hpp"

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