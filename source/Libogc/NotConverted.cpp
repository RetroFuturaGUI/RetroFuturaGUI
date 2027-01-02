/* What the GameCube's classes reach of the ones that don't draw with GX yet. Each does nothing here, or answers as if there
   were none of it. No popups, tabs, docked windows or tooltips. A class that gets its own Libogc.cpp file
   leaves this one
*/
#include "AudioSpectrum.hpp"
#include "ContextMenu.hpp"
#include "ContextObjects.hpp"
#include "EnvironmentView.hpp"
#include "IPopup.hpp"
#include "ShaderManager.hpp"
#include "ShapeCut.hpp"
#include "Tooltip.hpp"
#include "Window.hpp"
#include "WindowTab.hpp"
#include <cmath>

//The spectrum, whose transform is FFmpeg's. Its bands stay 0
RetroFuturaGUI::AudioSpectrum::AudioSpectrum() : _bands(_defaultBandCount, 0.0f) {}
RetroFuturaGUI::AudioSpectrum::~AudioSpectrum() {}
void RetroFuturaGUI::AudioSpectrum::SetBandCount(const uSize bandCount) { _bands.assign(bandCount, 0.0f); }
std::span<const f32> RetroFuturaGUI::AudioSpectrum::GetBands() const { return _bands; }

//Rectangles
RetroFuturaGUI::ShapeCut::ShapeCut(Projection* projection) : IRectangle(projection) {}
void RetroFuturaGUI::ShapeCut::Draw() {}
void RetroFuturaGUI::ShapeCut::SetShapes(std::span<const CutShape>) {}

//OpenGL's objects, which GX has none of
RetroFuturaGUI::ContextObject::~ContextObject() {}
void RetroFuturaGUI::ContextObject::DeletePending(Surface*) {}
void RetroFuturaGUI::ContextObject::ForgetContext(Surface*) {}
RetroFuturaGUI::Shader::~Shader() {}
void RetroFuturaGUI::ShaderManager::Init() {}

//What a widget shows over the others
RetroFuturaGUI::ContextMenu::~ContextMenu() {}
void RetroFuturaGUI::ContextMenu::Update() {}
bool RetroFuturaGUI::ContextMenu::DrawShown(Surface*) { return false; }

//It keeps what is set on it, but only a mouse resting on its widget would show it
RetroFuturaGUI::Tooltip::Tooltip(Projection* projection, IWidget* widget) : _hostProjection(*projection), _widget(widget) {}
RetroFuturaGUI::Tooltip::~Tooltip() {}
RetroFuturaGUI::WidgetText& RetroFuturaGUI::Tooltip::GetText() { return _text; }
const RetroFuturaGUI::WidgetText& RetroFuturaGUI::Tooltip::GetText() const { return _text; }
RetroFuturaGUI::Background& RetroFuturaGUI::Tooltip::GetBackground() { return _background; }
const RetroFuturaGUI::Background& RetroFuturaGUI::Tooltip::GetBackground() const { return _background; }
RetroFuturaGUI::Border& RetroFuturaGUI::Tooltip::GetBorder() { return _border; }
const RetroFuturaGUI::Border& RetroFuturaGUI::Tooltip::GetBorder() const { return _border; }
void RetroFuturaGUI::Tooltip::SetFontFamily(std::string_view, const f32, const FontSizeUnit, const PlatformBridge::Fonts::Slant, const PlatformBridge::Fonts::Weight) {}
void RetroFuturaGUI::Tooltip::SetDefaultFontFamily(std::string_view, const f32, const FontSizeUnit, const PlatformBridge::Fonts::Slant, const PlatformBridge::Fonts::Weight) {}
void RetroFuturaGUI::Tooltip::setSize() {}
void RetroFuturaGUI::Tooltip::Update() {}
bool RetroFuturaGUI::Tooltip::DrawShown(Surface*) { return false; }

RetroFuturaGUI::Surface* RetroFuturaGUI::EnvironmentView::redirectWindow(Surface* window) { return window; }
bool RetroFuturaGUI::EnvironmentView::IsDrawingWorld() { return false; }
bool RetroFuturaGUI::EnvironmentView::interactWorld(const bool) { return false; }
const std::optional<RetroFuturaGUI::EnvironmentView::ViewPointer>& RetroFuturaGUI::EnvironmentView::getViewPointer() { return _viewPointer; }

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
