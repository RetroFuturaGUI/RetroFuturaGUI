#include "FishtankVR.hpp"
#include "Environment.hpp"
#include "Window.hpp"
#include "WidgetRegistry.hpp"
#include "Controllers.hpp"
#include <algorithm>
#include <cmath>
#include <format>
#include <fstream>
#include <numbers>
#include <print>
#include <sstream>
#include <system_error>

RetroFuturaGUI::FishtankVR::FishtankVR(const IHierarchyNode& scene, Window* window)
    : _scene(scene), _window(window)
{ }

void RetroFuturaGUI::FishtankVR::SetWorld(std::string_view name)
{
    _worldName = name;
    _world = nullptr;
    _isWorldMissingReported = false;
}

const std::string& RetroFuturaGUI::FishtankVR::GetWorld() const
{
    return _worldName;
}

void RetroFuturaGUI::FishtankVR::SetEyeLimit(const f32 limit)
{
    _eyeLimit = std::max(limit, 0.0f);
}

f32 RetroFuturaGUI::FishtankVR::GetEyeLimit() const
{
    return _eyeLimit;
}

const std::optional<glm::vec3>& RetroFuturaGUI::FishtankVR::GetEye() const
{
    return _eye;
}

f32 RetroFuturaGUI::FishtankVR::GetHeadTurn() const
{
    if(FishtankSource::WiiRemote != _desk._Source)
        return 0.0f;

    return _headTracker.GetTurn();
}

void RetroFuturaGUI::FishtankVR::update()
{
    Environment* world { findWorld() };

    if(!world)
        return;

    const std::chrono::steady_clock::time_point now { std::chrono::steady_clock::now() };
    const f32 elapsed { std::clamp(std::chrono::duration<f32>(now - _lastUpdate).count(), 0.0f, 0.25f) };
    _lastUpdate = now;
    readDeskWhenChanged(elapsed);

    if(const std::optional<glm::vec3> eyeOffset { findEyeOffset(*world) })
    {
        _eyeOffset = limitEyeOffset(*eyeOffset, *world);
        _sinceSeen = 0.0f;
    }
    else
        _sinceSeen += elapsed;

    const f32 step { elapsed / _easeTime };
    _presence = _holdTime >= _sinceSeen ? std::min(_presence + step, 1.0f) : std::max(_presence - step, 0.0f);
    world->SetEyeOffset(_eyeOffset * glm::smoothstep(0.0f, 1.0f, _presence));

    const std::optional<WindowScreen> screen { findWindowScreen() };

    if(!screen)
        return;

    followOtherScreens(*world, *screen);
}

RetroFuturaGUI::Environment* RetroFuturaGUI::FishtankVR::findWorld()
{
    if(Environment* world { _world.Get() })
        return world;

    if(_worldName.empty())
        return nullptr;

    _world = WidgetRegistry::FindBelow<Environment>(_scene, _worldName);

    if(!_world && !_isWorldMissingReported)
    {
        std::println("ERROR::FISHTANKVR::NO_ENVIRONMENT::{}::{}", _scene.GetName(), _worldName);
        _isWorldMissingReported = true;
    }

    return _world.Get();
}

void RetroFuturaGUI::FishtankVR::readDeskWhenChanged(const f32 elapsed)
{
    _sinceDeskRead += elapsed;

    if(_deskReadInterval > _sinceDeskRead)
        return;

    _sinceDeskRead = 0.0f;
    const std::string& layoutFile { Window::GetLayoutFile() };

    if(layoutFile.empty())
        return;

    const std::filesystem::path path { std::u8string(layoutFile.begin(), layoutFile.end()) };
    std::error_code error;
    const std::filesystem::file_time_type fileTime { std::filesystem::last_write_time(path, error) };

    if(error || fileTime == _deskFileTime)
        return;

    std::ifstream file { path, std::ios::binary };

    if(!file)
        return;

    std::stringstream text;
    text << file.rdbuf();
    _desk = DeskLayout::Read(text.str());
    _deskFileTime = fileTime;
}

std::optional<glm::vec3> RetroFuturaGUI::FishtankVR::findEyeOffset(const Environment& world)
{
    _eye.reset();

    if(FishtankSource::Mouse == _desk._Source)
        return findMouseEyeOffset(world);

    const std::optional<WindowScreen> screen { findWindowScreen() };

    if(!screen)
        return std::nullopt;

    if(FishtankSource::Simulated == _desk._Source)
    {
        _eye = getSimulatedEye();
        return toEyeOffset(*_eye, *screen, world);
    }

    //The tracker works from the bar, which faces along its own z. turned by the bar's angle from the screens' z
    const glm::vec3 barCentre { getSensorBarCentre(*screen) };
    const f32 barAngle { glm::radians(_desk._SensorBarAngle) };
    const std::optional<glm::vec3> eye { findWiiRemoteEye() };

    if(!eye)
        return std::nullopt;

    _eye = barCentre + turnAroundUp(*eye, barAngle);
    return toEyeOffset(*_eye, *screen, world);
}

std::optional<glm::vec3> RetroFuturaGUI::FishtankVR::findMouseEyeOffset(const Environment& world) const
{
    if(!_window)
        return std::nullopt;

    Surface* surface { _window->GetSurface() };

    if(!surface)
        return std::nullopt;

    i32
        mouseX { 0 },
        mouseY { 0 },
        width { 0 },
        height { 0 };

    if(!surface->GetMousePosition(mouseX, mouseY))
        return std::nullopt;

    surface->GetSize(width, height);

    if(0 > mouseX || width <= mouseX || 0 > mouseY || height <= mouseY)
        return std::nullopt;

    //The pointer comes top-down, the layout runs bottom-up.
    const glm::vec2 pointer { static_cast<f32>(mouseX), static_cast<f32>(height - mouseY) };
    return glm::vec3(pointer - glm::vec2(world.GetPosition()), 0.0f);
}

std::optional<glm::vec3> RetroFuturaGUI::FishtankVR::findWiiRemoteEye()
{
    const std::vector<PlatformBridge::Controller>& controllers { PlatformBridge::Controllers::GetControllers() };
    const auto found { std::ranges::find(controllers, PlatformBridge::ControllerKind::WiiRemote, &PlatformBridge::Controller::_Kind) };

    if(controllers.end() == found)
    {
        _wiiRemoteId.reset();
        return std::nullopt;
    }

    if(found->_Id != _wiiRemoteId)
    {
        _headTracker.Reset();
        _wiiRemoteId = found->_Id;
    }

    const PlatformBridge::WiiRemote* wiiRemote { PlatformBridge::Controllers::GetWiiRemote(found->_Id) };

    if(!wiiRemote)
        return std::nullopt;

    return _headTracker.Update(*wiiRemote, _desk._SensorBarWidth, _desk._EyeOffset);
}

glm::vec3 RetroFuturaGUI::FishtankVR::getSimulatedEye() const
{
    const f32
        seconds { std::chrono::duration<f32>(std::chrono::steady_clock::now() - _start).count() },
        angle { 2.0f * std::numbers::pi_v<f32> * seconds / _simulatedPeriod };

    return _simulatedCenter + _simulatedReach * glm::vec3(std::sin(angle), 0.0f, std::sin(2.0f * angle));
}

std::optional<RetroFuturaGUI::FishtankVR::WindowScreen> RetroFuturaGUI::FishtankVR::findWindowScreen()
{
    if(!_window)
        return std::nullopt;

    Surface* surface { _window->GetSurface() };

    if(!surface)
        return std::nullopt;

    const Screen* windowScreen { _window->GetScreen() };

    if(!windowScreen)
        return std::nullopt;

    glm::ivec2
        windowPosition { 0 },
        windowSize { 0 };
    surface->GetPosition(windowPosition.x, windowPosition.y);
    surface->GetSize(windowSize.x, windowSize.y);

    bool isGuessed { false };
    const glm::vec2 size { DeskPlacement::GetSize(_desk, *windowScreen, isGuessed) };
    const f32 pixelsPerMm { static_cast<f32>(windowScreen->GetRectangle()._Size.x) / std::max(size.x, 1.0f) };

    if(isGuessed && _guessedScreens.end() == std::ranges::find(_guessedScreens, windowScreen->GetName()))
    {
        std::println("WARNING::FISHTANKVR::NO_SCREEN_SIZE::{}::guessing {:.0f} dpi; set DiagonalSize under [FishtankVR][{}]", windowScreen->GetName(), pixelsPerMm * 25.4f, windowScreen->GetName());
        _guessedScreens.push_back(windowScreen->GetName());
    }

    return WindowScreen
    {
        ._Name = windowScreen->GetName(),
        ._Rectangle = windowScreen->GetRectangle(),
        ._Size = size,
        ._WindowPosition = glm::vec2(windowPosition),
        ._WindowSize = glm::vec2(windowSize),
        ._PixelsPerMm = pixelsPerMm
    };
}

glm::vec3 RetroFuturaGUI::FishtankVR::getSensorBarCentre(const WindowScreen& screen) const
{
    if(_desk._SensorBarPosition)
        return *_desk._SensorBarPosition;

    return glm::vec3(0.0f, (0.5f * screen._Size.y + _sensorBarGap) * (SensorBarSide::Top == _desk._SensorBarSide ? 1.0f : -1.0f), 0.0f);
}

glm::vec3 RetroFuturaGUI::FishtankVR::turnAroundUp(const glm::vec3& point, const f32 angle)
{
    //Positive turns the front, +z, toward the right, +x
    const f32
        cosine { std::cos(angle) },
        sine { std::sin(angle) };
    return glm::vec3(point.x * cosine + point.z * sine, point.y, point.z * cosine - point.x * sine);
}

glm::vec3 RetroFuturaGUI::FishtankVR::toWindow(const glm::vec3& point, const WindowScreen& screen)
{
    const ScreenRectangle& rectangle { screen._Rectangle };
    const glm::vec2 middle { glm::vec2(rectangle._Position) + 0.5f * glm::vec2(rectangle._Size) };

    //Onto the desktop, whose pixels run top-down, then into the window's, which run bottom-up.
    const glm::vec2 onDesktop { middle.x + point.x * screen._PixelsPerMm, middle.y - point.y * screen._PixelsPerMm };
    return glm::vec3(onDesktop.x - screen._WindowPosition.x, screen._WindowSize.y - (onDesktop.y - screen._WindowPosition.y), point.z * screen._PixelsPerMm);
}

glm::vec3 RetroFuturaGUI::FishtankVR::toEyeOffset(const glm::vec3& eye, const WindowScreen& screen, const Environment& world)
{
    const glm::vec3 inWindow { toWindow(eye, screen) };
    return glm::vec3(glm::vec2(inWindow) - glm::vec2(world.GetPosition()), inWindow.z - world.GetPerspective());
}

glm::vec3 RetroFuturaGUI::FishtankVR::toWorld(const glm::vec3& point, const WindowScreen& screen, const Environment& world)
{
    return (toWindow(point, screen) - world.GetPosition()) / std::max(world.GetScale(), 0.001f);
}

glm::vec3 RetroFuturaGUI::FishtankVR::limitEyeOffset(const glm::vec3& offset, const Environment& world) const
{
    const glm::vec2 reach { glm::vec2(world.GetSize()) * _eyeLimit };
    const f32 viewingDistance { world.GetPerspective() };
    return glm::vec3(glm::clamp(glm::vec2(offset), -reach, reach), std::max(offset.z, (_closestDistance - 1.0f) * viewingDistance));
}

void RetroFuturaGUI::FishtankVR::followOtherScreens(Environment& world, const WindowScreen& screen)
{
    const Screen* mainScreen { ScreenManager::GetScreen(screen._Name) };

    if(!mainScreen)
        return;

    placeScreensWhenChanged(*mainScreen);
    openScreenWindows(world);

    //The eye the main screen shows the room from now, eased and limited as there in the world's units
    const f32 scale { std::max(world.GetScale(), 0.001f) };
    const glm::vec3 eyeOffset { world.GetEyeOffset() };
    const glm::vec3 eye { glm::vec3(glm::vec2(eyeOffset), world.GetPerspective() + eyeOffset.z - world.GetPosition().z) / scale };

    for(const std::unique_ptr<FishtankScreen>& otherScreen : _otherScreens)
    {
        if(!otherScreen)
            continue;

        const auto placed { std::ranges::find(_placedScreens, otherScreen->GetScreenName(), &PlacedScreen::_Name) };

        if(_placedScreens.end() == placed)
            continue;

        otherScreen->SetView(toWorld(placed->_LowerLeft, screen, world), toWorld(placed->GetLowerRight(), screen, world), toWorld(placed->GetUpperLeft(), screen, world), eye);
    }
}

void RetroFuturaGUI::FishtankVR::placeScreensWhenChanged(const Screen& mainScreen)
{
    std::string key { std::format("{}|{}", mainScreen.GetName(), _deskFileTime.time_since_epoch().count()) };

    for(const Screen& connected : ScreenManager::GetScreens())
        key += std::format("|{}@{},{} {}x{}", connected.GetName(), connected.GetRectangle()._Position.x, connected.GetRectangle()._Position.y, connected.GetRectangle()._Size.x, connected.GetRectangle()._Size.y);

    if(key == _placementKey)
        return;

    _placementKey = std::move(key);
    _placedScreens = DeskPlacement::Place(_desk, mainScreen);
}

void RetroFuturaGUI::FishtankVR::openScreenWindows(Environment& world)
{
    if(!_window)
        return;

    //Those on screens no longer placed close first, the main screen being placed always
    std::erase_if(_otherScreens, [this](const std::unique_ptr<FishtankScreen>& otherScreen)
    {
        return !otherScreen || _placedScreens.end() == std::ranges::find(_placedScreens, otherScreen->GetScreenName(), &PlacedScreen::_Name);
    });

    for(uSize index = 1; index < _placedScreens.size(); ++index)
    {
        const std::string& name { _placedScreens[index]._Name };
        const Screen* connected { ScreenManager::GetScreen(name) };

        if(!connected)
            continue;

        const auto open { std::ranges::find_if(_otherScreens, [&name](const std::unique_ptr<FishtankScreen>& otherScreen) { return otherScreen && otherScreen->GetScreenName() == name; }) };

        if(_otherScreens.end() != open)
        {
            (*open)->Fill(*connected);
            continue;
        }

        _otherScreens.push_back(std::make_unique<FishtankScreen>(*_window, *connected, world));
    }
}