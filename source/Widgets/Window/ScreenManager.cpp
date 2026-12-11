#include "ScreenManager.hpp"
#include <algorithm>
#include <cmath>

RetroFuturaGUI::Screen::Screen(const PlatformBridge::MonitorInfo& monitor)
    : _name(monitor._Name),
      _rectangle(ScreenRectangle { ._Position = glm::ivec2(monitor._X, monitor._Y), ._Size = glm::ivec2(monitor._Width, monitor._Height) }),
      _workArea(ScreenRectangle { ._Position = glm::ivec2(monitor._WorkX, monitor._WorkY), ._Size = glm::ivec2(monitor._WorkWidth, monitor._WorkHeight) }),
      _physicalSize(static_cast<f32>(monitor._PhysicalWidth), static_cast<f32>(monitor._PhysicalHeight)),
      _scalingFactor(monitor._ScalingFactor),
      _refreshRate(monitor._RefreshRate),
      _orientation(static_cast<ScreenOrientation>(monitor._Orientation)),
      _isPrimary(monitor._IsPrimary)
{

}

const std::string& RetroFuturaGUI::Screen::GetName() const
{
    return _name;
}

const RetroFuturaGUI::ScreenRectangle& RetroFuturaGUI::Screen::GetRectangle() const
{
    return _rectangle;
}

const RetroFuturaGUI::ScreenRectangle& RetroFuturaGUI::Screen::GetWorkArea() const
{
    return _workArea;
}

glm::ivec2 RetroFuturaGUI::Screen::GetResolution() const
{
    return glm::ivec2(glm::round(glm::vec2(_rectangle._Size) * _scalingFactor));
}

RetroFuturaGUI::ScreenOrientation RetroFuturaGUI::Screen::GetOrientation() const
{
    return _orientation;
}

f32 RetroFuturaGUI::Screen::GetScalingFactor() const
{
    return _scalingFactor;
}

f32 RetroFuturaGUI::Screen::GetRefreshRate() const
{
    return _refreshRate;
}

bool RetroFuturaGUI::Screen::IsPrimary() const
{
    return _isPrimary;
}

glm::vec2 RetroFuturaGUI::Screen::GetPhysicalSize() const
{
    return _physicalSize;
}

bool RetroFuturaGUI::Screen::Contains(const glm::ivec2& desktopPoint) const
{
    const glm::ivec2 end { _rectangle._Position + _rectangle._Size };
    return _rectangle._Position.x <= desktopPoint.x && end.x > desktopPoint.x && _rectangle._Position.y <= desktopPoint.y && end.y > desktopPoint.y;
}

void RetroFuturaGUI::ScreenManager::Refresh()
{
    PlatformBridge::Monitors::Refresh();
    _screens.clear();

    for(const PlatformBridge::MonitorInfo& monitor : PlatformBridge::Monitors::GetMonitors())
        _screens.emplace_back(monitor);

    _isRead = true;
}

const std::vector<RetroFuturaGUI::Screen>& RetroFuturaGUI::ScreenManager::GetScreens()
{
    if(!_isRead)
        Refresh();

    return _screens;
}

const RetroFuturaGUI::Screen* RetroFuturaGUI::ScreenManager::GetScreen(std::string_view name)
{
    const std::vector<Screen>& screens { GetScreens() };
    const auto found { std::ranges::find(screens, name, &Screen::GetName) };
    return screens.end() == found ? nullptr : &*found;
}

const RetroFuturaGUI::Screen* RetroFuturaGUI::ScreenManager::GetScreenAt(const glm::ivec2& desktopPoint)
{
    const std::vector<Screen>& screens { GetScreens() };
    const auto found { std::ranges::find_if(screens, [&desktopPoint](const Screen& screen) { return screen.Contains(desktopPoint); }) };
    return screens.end() == found ? nullptr : &*found;
}