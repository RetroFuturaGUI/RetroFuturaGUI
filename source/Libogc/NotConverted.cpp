/* What the GameCube's classes reach of the ones that don't draw with GX yet. Each does nothing here, or answers as if there
   were none of it. No popups, tabs, docked windows, tooltips, images or models. A class that gets its own Libogc.cpp file
   leaves this one
*/
#include "ContextMenu.hpp"
#include "ContextObjects.hpp"
#include "EnvironmentView.hpp"
#include "GlowRectangle.hpp"
#include "IDropDown.hpp"
#include "InnerGlowRectangle.hpp"
#include "IPopup.hpp"
#include "Mesh.hpp"
#include "ResourceManager.hpp"
#include "ShaderManager.hpp"
#include "ShadowRectangle.hpp"
#include "ShapeCut.hpp"
#include "SvgTexture.hpp"
#include "TextEditor.hpp"
#include "Texture.hpp"
#include "Tooltip.hpp"
#include "Window.hpp"
#include "WindowTab.hpp"
#include <cmath>

//Rectangles
RetroFuturaGUI::GlowRectangle::GlowRectangle(Projection* projection, Glow* glow) : IRectangle(projection), _glow(glow) {}
void RetroFuturaGUI::GlowRectangle::Draw() {}
void RetroFuturaGUI::GlowRectangle::SetCaster(const ShadowCaster&, const GlowEdge) {}

RetroFuturaGUI::InnerGlowRectangle::InnerGlowRectangle(Projection* projection, InnerGlow* innerGlow) : IRectangle(projection), _innerGlow(innerGlow) {}
void RetroFuturaGUI::InnerGlowRectangle::Draw() {}
void RetroFuturaGUI::InnerGlowRectangle::SetCaster(const ShadowCaster&) {}

RetroFuturaGUI::ShadowRectangle::ShadowRectangle(Projection* projection, DropShadow* shadow) : IRectangle(projection), _shadow(shadow) {}
void RetroFuturaGUI::ShadowRectangle::Draw() {}
void RetroFuturaGUI::ShadowRectangle::SetCaster(const ShadowCaster&) {}

RetroFuturaGUI::ShapeCut::ShapeCut(Projection* projection) : IRectangle(projection) {}
void RetroFuturaGUI::ShapeCut::Draw() {}
void RetroFuturaGUI::ShapeCut::SetShapes(std::span<const CutShape>) {}

//OpenGL's objects, which GX has none of
RetroFuturaGUI::ContextObject::~ContextObject() {}
void RetroFuturaGUI::ContextObject::DeletePending(Surface*) {}
void RetroFuturaGUI::ContextObject::ForgetContext(Surface*) {}
RetroFuturaGUI::Shader::~Shader() {}
void RetroFuturaGUI::ShaderManager::Init() {}

//Images, SVGs and models
RetroFuturaGUI::ITexture::~ITexture() {}
u32 RetroFuturaGUI::ITexture::GetID() const { return _id; }
std::optional<RetroFuturaGUI::DecodedImage> RetroFuturaGUI::Texture::DecodeFile(const std::filesystem::path&, const bool, const i32) { return std::nullopt; }
RetroFuturaGUI::Mesh::~Mesh() {}

RetroFuturaGUI::SvgTexture::~SvgTexture() {}
void RetroFuturaGUI::SvgTexture::Draw() {}
void RetroFuturaGUI::SvgTexture::SetSize(const Vector2&) {}
void RetroFuturaGUI::SvgTexture::SetPosition(const Vector3&) {}
void RetroFuturaGUI::SvgTexture::SetRotation(const Vector3&) {}
void RetroFuturaGUI::SvgTexture::SetPathFill(std::string_view, const SvgPathFill&) {}
void RetroFuturaGUI::SvgTexture::Rasterize(IntVector2) {}
f32 RetroFuturaGUI::SvgTexture::GetAspectRatio() const { return 0.0f; }

RetroFuturaGUI::Texture* RetroFuturaGUI::ResourceManager::GetTexture(std::string_view) { return nullptr; }
std::unique_ptr<RetroFuturaGUI::SvgTexture> RetroFuturaGUI::ResourceManager::CreateSvgTexture(std::string_view, Projection*, const IntVector2) { return nullptr; }
void RetroFuturaGUI::ResourceManager::Free(std::string_view) {}
void RetroFuturaGUI::ResourceManager::Release() {}
uSize RetroFuturaGUI::ResourceManager::hashPath(std::string_view path) { return std::hash<std::string_view> {}(path); }
void RetroFuturaGUI::ResourceManager::adoptTexture(std::string_view, DecodedImage&&) {}
void RetroFuturaGUI::ResourceManager::adoptSvgSource(std::string_view, std::string&&) {}
RetroFuturaGUI::ResourceManager::LoadedModel* RetroFuturaGUI::ResourceManager::adoptModel(std::string_view, PreparedModel&&) { return nullptr; }
std::optional<RetroFuturaGUI::ResourceManager::PreparedModel> RetroFuturaGUI::ResourceManager::prepareModel(std::string_view, const bool) { return std::nullopt; }

//What a widget shows over the others
RetroFuturaGUI::ContextMenu::~ContextMenu() {}
void RetroFuturaGUI::ContextMenu::Update() {}
bool RetroFuturaGUI::ContextMenu::DrawShown(Surface*) { return false; }
RetroFuturaGUI::Tooltip::~Tooltip() {}
void RetroFuturaGUI::Tooltip::Update() {}
bool RetroFuturaGUI::Tooltip::DrawShown(Surface*) { return false; }
void RetroFuturaGUI::IDropDown::DrawShown() {}
void RetroFuturaGUI::IDropDown::CaptureUnderOpenList(const IHierarchyNode*, Surface*, PointerState&) {}
RetroFuturaGUI::Surface* RetroFuturaGUI::EnvironmentView::redirectWindow(Surface* window) { return window; }
const std::optional<RetroFuturaGUI::EnvironmentView::ViewPointer>& RetroFuturaGUI::EnvironmentView::getViewPointer() { return _viewPointer; }
bool RetroFuturaGUI::IDropDown::IsOpenListAt(Surface*, const Vector2&) { return false; }
bool RetroFuturaGUI::TextEditor::HasKeyboardFocus() const { return false; }

//The context menu's list of items. Never made, but a widget's destructor reaches it
RetroFuturaGUI::IDropDown::~IDropDown() {}
bool RetroFuturaGUI::IDropDown::IsPointInsideOpenDropDown(const Vector2&) const { return false; }
void RetroFuturaGUI::IDropDown::applyColors(const ColorState) {}
bool RetroFuturaGUI::IDropDown::takeSelectionDirection(const SelectionDirection) { return false; }
bool RetroFuturaGUI::IDropDown::takeSelectionBack() { return false; }
void RetroFuturaGUI::ExtendedComboBox::Draw() {}
bool RetroFuturaGUI::ExtendedComboBox::IsPointInsideOpenDropDown(const Vector2&) const { return false; }
void RetroFuturaGUI::ExtendedComboBox::SetDropDownPosition(const DropDownPosition) {}
void RetroFuturaGUI::ExtendedComboBox::RemoveItem(const uSize) {}
void RetroFuturaGUI::ExtendedComboBox::SetFontFamily(std::string_view, const f32, const FontSizeUnit, const PlatformBridge::Fonts::Slant, const PlatformBridge::Fonts::Weight) {}
void RetroFuturaGUI::ExtendedComboBox::SetTextAlignment(const TextAlignment) {}
void RetroFuturaGUI::ExtendedComboBox::SetTextPadding(const f32) {}
void RetroFuturaGUI::ExtendedComboBox::applySize(const Vector3&) {}
void RetroFuturaGUI::ExtendedComboBox::applyPosition(const Vector3&) {}
void RetroFuturaGUI::ExtendedComboBox::applyColors(const ColorState) {}
void RetroFuturaGUI::ExtendedComboBox::interact() {}
void RetroFuturaGUI::ExtendedComboBox::update() {}
void RetroFuturaGUI::ExtendedComboBox::selectItem(const uSize) {}
void RetroFuturaGUI::ExtendedComboBox::drawDropDown() {}

//Popups
RetroFuturaGUI::Window* RetroFuturaGUI::IPopup::GetWindow() const { return nullptr; }
void RetroFuturaGUI::IPopup::takeBack() {}
void RetroFuturaGUI::Window::interactPopups() {}
void RetroFuturaGUI::Window::updatePopups() {}
void RetroFuturaGUI::Window::drawPopups() {}
void RetroFuturaGUI::Window::refuseCloseWhileBlocked() {}
bool RetroFuturaGUI::Window::IsBlockedByPopup() const { return false; }
RetroFuturaGUI::Window* RetroFuturaGUI::Window::getTopPopupWindow() { return this; }

//Docking and window tabs: the television shows one window
void RetroFuturaGUI::Window::Undock() {}
RetroFuturaGUI::Window* RetroFuturaGUI::Window::getDockRoot() { return this; }
void RetroFuturaGUI::Window::followDocking() {}
void RetroFuturaGUI::Window::followMinimize() {}
void RetroFuturaGUI::Window::updateDockSnap() {}
void RetroFuturaGUI::Window::fadeDockPreview() {}
std::array<bool, 4> RetroFuturaGUI::Window::getSquaredCorners() const { return { true, true, true, true }; } //the television's corners aren't cut.

RetroFuturaGUI::Window::DockRect RetroFuturaGUI::Window::getScreenRect() const
{
    DockRect rect {};

    if(!_window)
        return rect;

    _window->GetSize(rect._Size._X, rect._Size._Y);
    return rect;
}

void RetroFuturaGUI::WindowTab::hideDropPreview() {}
bool RetroFuturaGUI::Window::IsInTab() const { return false; }
bool RetroFuturaGUI::Window::isRegisteredWindowTab(const WindowTab*) { return false; }
RetroFuturaGUI::Window* RetroFuturaGUI::Window::getTabHostWindow() const { return nullptr; }
void RetroFuturaGUI::Window::resetShownTabs() {}
bool RetroFuturaGUI::Window::readTurnedTabPointer(Surface*, PointerState&) { return false; }
void RetroFuturaGUI::Window::followCursor() {}

RetroFuturaGUI::IntVector2 RetroFuturaGUI::Window::windowPointToScreen(const Vector2& windowPoint) const
{
    //The window is the screen, whose y runs downward
    const f32 height { _projection ? _projection->GetResolution()._Y : 0.0f };
    return IntVector2(static_cast<i32>(std::lround(windowPoint._X)), static_cast<i32>(std::lround(height - windowPoint._Y)));
}

//The layout file, for which the console has no place yet
void RetroFuturaGUI::Window::SaveLayout() {}
void RetroFuturaGUI::Window::loadLayoutOnce() {}
void RetroFuturaGUI::Window::saveLayoutIfChanged() {}
void RetroFuturaGUI::Window::watchLayout() {}
