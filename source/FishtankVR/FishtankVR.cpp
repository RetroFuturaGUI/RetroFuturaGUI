#include "FishtankVR.hpp"
#include "FishtankSettings.hpp"
#include "MessagePopup.hpp"
#include "Environment.hpp"
#include "Window.hpp"
#include "WidgetRegistry.hpp"
#include "Controllers.hpp"
#include "Math.hpp"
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

const std::optional<RetroFuturaGUI::Vector3>& RetroFuturaGUI::FishtankVR::GetEye() const
{
    return _eye;
}

f32 RetroFuturaGUI::FishtankVR::GetHeadTurn() const
{
    if(FishtankSource::WiiRemote != getShownDesk()._Source)
        return 0.0f;

    return _headTracker.GetTurn();
}

RetroFuturaGUI::DeskLayout RetroFuturaGUI::FishtankVR::GetDesk() const
{
    if(!_window)
        return _desk;

    const Screen* windowScreen { _window->GetScreen() };

    if(!windowScreen)
        return _desk;

    return DeskPlacement::Convert(_desk, *windowScreen);
}

bool RetroFuturaGUI::FishtankVR::SaveDesk(const DeskLayout& desk)
{
    const std::filesystem::path path { getLayoutPath() };

    if(path.empty())
        return false;

    DeskLayout saved { desk };

    for(DeskScreen& screen : saved._Screens)
    {
        const Screen* connected { ScreenManager::GetScreen(screen._Name) };

        if(!connected)
            continue; //keeps what it had when it was set up!

        screen._Resolution = connected->GetResolution();
        screen._Orientation = connected->GetOrientation();
    }

    std::stringstream text;

    if(std::ifstream file { path, std::ios::binary })
        text << file.rdbuf();

    const std::string written { DeskLayout::Write(text.str(), saved) };

    {
        std::ofstream file { path, std::ios::binary | std::ios::trunc };

        if(!file)
            return false;

        file << written;
    }

    std::error_code error;
    _desk = DeskLayout::Read(written);
    _deskFileTime = std::filesystem::last_write_time(path, error);
    _placementKey.clear();
    return true;
}

void RetroFuturaGUI::FishtankVR::OpenSettings()
{
    if(!_window)
        return;

    const Screen* windowScreen { _window->GetScreen() };

    if(!windowScreen)
        return;

    //The screens show the popup's desk while it is open. OK keeps it, closing it otherwise puts the saved one back
    std::unique_ptr<FishtankSettings> settings { std::make_unique<FishtankSettings>(*this, _desk, *windowScreen) };
    settings->Connect_OnResult([this](const DeskLayout& desk)
    {
        showDesk(nullptr);
        SaveDesk(desk);
    }, false);
    settings->Connect_OnDismiss([this]() { showDesk(nullptr); }, false);
    _window->PushPopup(std::move(settings));
}

void RetroFuturaGUI::FishtankVR::checkSetupOnce(const f32 elapsed)
{
    if(_isSetupChecked)
        return;

    //A moment after the scene first shows, so its window is up when a popup opens over it
    _sinceShown += elapsed;

    if(_setupCheckDelay > _sinceShown)
        return;

    _isSetupChecked = true;

    if(!_window || Window::GetLayoutFile().empty())
        return; //nowhere to keep a setup

    if(_desk._Screens.empty())
    {
        OpenSettings();
        return;
    }

    const std::string changes { describeScreenChanges() };

    if(changes.empty())
        return;

    MessagePopup* warning { _window->OpenPopup(PopupTypes::Warning, "The screens changed", changes + "\nOK opens Fishtank VR's screen settings. Closed, it goes on with the screens as they were set up.") };

    if(!warning)
        return;

    warning->Connect_OnResult([this]() { OpenSettings(); }, false);
}

std::string RetroFuturaGUI::FishtankVR::describeScreenChanges() const
{
    std::string changes {};

    //Those that show the room and are gone, and those whose picture differs from when they were set up
    for(const DeskScreen& screen : _desk._Screens)
    {
        const Screen* connected { ScreenManager::GetScreen(screen._Name) };

        if(!connected)
        {
            if(screen._ShowsRoom)
                changes += std::format("{} isn't connected.\n", screen._Name);

            continue;
        }

        const IntVector2 resolution { connected->GetResolution() };

        if(IntVector2(0) != screen._Resolution && resolution != screen._Resolution)
            changes += std::format("{} shows {} x {} pixels, set up at {} x {}.\n", screen._Name, resolution._X, resolution._Y, screen._Resolution._X, screen._Resolution._Y);

        if(screen._Orientation && *screen._Orientation != connected->GetOrientation())
            changes += std::format("{} is turned differently than when it was set up.\n", screen._Name);
    }

    for(const Screen& connected : ScreenManager::GetScreens())
    {
        if(_desk.FindScreen(connected.GetName()))
            continue;

        changes += std::format("{} is new.\n", connected.GetName());
    }

    return changes;
}

const RetroFuturaGUI::DeskLayout& RetroFuturaGUI::FishtankVR::getShownDesk() const
{
    return _shownDesk ? *_shownDesk : _desk;
}

void RetroFuturaGUI::FishtankVR::showDesk(const DeskLayout* desk)
{
    _shownDesk = desk ? std::optional<DeskLayout>(*desk) : std::nullopt;
    _placementKey.clear(); //stood anew on the next update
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

    //The screens stand first, since the sensor bar's default place is below the main screen's box
    const std::optional<WindowScreen> screen { findWindowScreen() };

    if(screen)
    {
        placeScreensWhenChanged(*screen);
        world->SetWindowTilt(Math::RadiansToDegrees(_mainTilt), toWindow(Vector3(0.0f), *screen)._Y); //around the level line through the picture's middle
        checkSetupOnce(elapsed);
    }

    if(const std::optional<Vector3> eyeOffset { findEyeOffset(*world) })
    {
        _eyeOffset = limitEyeOffset(*eyeOffset, *world);
        _sinceSeen = 0.0f;
    }
    else
        _sinceSeen += elapsed;

    const f32 step { elapsed / _easeTime };
    _presence = _holdTime >= _sinceSeen ? std::min(_presence + step, 1.0f) : std::max(_presence - step, 0.0f);
    world->SetEyeOffset(_eyeOffset * (_presence * _presence * (3.0f - 2.0f * _presence)));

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
    const std::filesystem::path path { getLayoutPath() };

    if(path.empty())
        return;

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

std::filesystem::path RetroFuturaGUI::FishtankVR::getLayoutPath()
{
    const std::string& layoutFile { Window::GetLayoutFile() };
    return std::filesystem::path(std::u8string(layoutFile.begin(), layoutFile.end())); //the name is UTF-8
}

std::optional<RetroFuturaGUI::Vector3> RetroFuturaGUI::FishtankVR::findEyeOffset(const Environment& world)
{
    _eye.reset();

    if(FishtankSource::Mouse == getShownDesk()._Source)
        return findMouseEyeOffset(world);

    const std::optional<WindowScreen> screen { findWindowScreen() };

    if(!screen)
        return std::nullopt;

    if(FishtankSource::Simulated == getShownDesk()._Source)
    {
        _eye = getSimulatedEye();
        return toEyeOffset(*_eye, *screen, world);
    }

    //The tracker works from the bar, which faces along its own z. Tilted up by the bar's tilt, then turned by its angle.
    const std::optional<Vector3> eye { findWiiRemoteEye() };

    if(!eye)
        return std::nullopt;

    _eye = getSensorBarCentre() + DeskPlacement::TurnAroundUp(DeskPlacement::TiltBack(*eye, Math::DegreesToRadians(getShownDesk()._SensorBarTilt)), Math::DegreesToRadians(getShownDesk()._SensorBarAngle));
    return toEyeOffset(*_eye, *screen, world);
}

std::optional<RetroFuturaGUI::Vector3> RetroFuturaGUI::FishtankVR::findMouseEyeOffset(const Environment& world) const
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
    const Vector2 pointer { static_cast<f32>(mouseX), static_cast<f32>(height - mouseY) };
    return Vector3(pointer - world.GetPosition().GetXY(), 0.0f);
}

const PlatformBridge::Controller* RetroFuturaGUI::FishtankVR::findTrackingController() const
{
    const std::vector<PlatformBridge::Controller>& controllers { PlatformBridge::Controllers::GetControllers() };
    const u32 player { getShownDesk()._WiiRemotePlayer };
    const auto found { std::ranges::find_if(controllers, [player](const PlatformBridge::Controller& controller)
        {
            return PlatformBridge::ControllerKind::WiiRemote == controller._Kind && (0 == player || player == controller._PlayerNumber);
        }) };

    return controllers.end() == found ? nullptr : &*found;
}

std::optional<RetroFuturaGUI::Vector3> RetroFuturaGUI::FishtankVR::findWiiRemoteEye()
{
    const PlatformBridge::Controller* found { findTrackingController() };

    if(!found)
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

    return _headTracker.Update(*wiiRemote, getShownDesk()._SensorBarWidth, getShownDesk()._EyeOffset);
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::FishtankVR::getSimulatedEye() const
{
    const f32
        seconds { std::chrono::duration<f32>(std::chrono::steady_clock::now() - _start).count() },
        angle { 2.0f * std::numbers::pi_v<f32> * seconds / _simulatedPeriod };

    return _simulatedCenter + _simulatedReach * Vector3(std::sin(angle), 0.0f, std::sin(2.0f * angle));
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

    IntVector2
        windowPosition { 0 },
        windowSize { 0 };
    surface->GetPosition(windowPosition._X, windowPosition._Y);
    surface->GetSize(windowSize._X, windowSize._Y);

    bool isGuessed { false };
    const Vector2 size { DeskPlacement::GetSize(getShownDesk(), *windowScreen, isGuessed) };
    const f32 pixelsPerMm { static_cast<f32>(windowScreen->GetRectangle()._Size._X) / std::max(size._X, 1.0f) };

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
        ._WindowPosition = Vector2(windowPosition),
        ._WindowSize = Vector2(windowSize),
        ._PixelsPerMm = pixelsPerMm
    };
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::FishtankVR::getSensorBarCentre() const
{
    if(_placedScreens.empty())
        return getShownDesk()._SensorBarPosition.value_or(Vector3(0.0f));

    return DeskPlacement::GetSensorBarCentre(getShownDesk(), _placedScreens.front());
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::FishtankVR::toWindow(const Vector3& point, const WindowScreen& screen)
{
    const ScreenRectangle& rectangle { screen._Rectangle };
    const Vector2 middle { Vector2(rectangle._Position) + 0.5f * Vector2(rectangle._Size) };

    //Onto the desktop, whose pixels run top-down, then into the window's, which run bottom-up.
    const Vector2 onDesktop { middle._X + point._X * screen._PixelsPerMm, middle._Y - point._Y * screen._PixelsPerMm };
    return Vector3(onDesktop._X - screen._WindowPosition._X, screen._WindowSize._Y - (onDesktop._Y - screen._WindowPosition._Y), point._Z * screen._PixelsPerMm);
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::FishtankVR::toEyeOffset(const Vector3& eye, const WindowScreen& screen, const Environment& world) const
{
    //The window lies in the main screen's picture, which leans back by its tilt. The eye is seen from there.
    const Vector3 inWindow { toWindow(DeskPlacement::TiltBack(eye, -_mainTilt), screen) };
    return Vector3(inWindow.GetXY() - world.GetPosition().GetXY(), inWindow._Z - world.GetPerspective());
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::FishtankVR::toWorld(const Vector3& point, const WindowScreen& screen, const Environment& world)
{
    return (toWindow(point, screen) - world.GetPosition()) / std::max(world.GetScale(), 0.001f);
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::FishtankVR::limitEyeOffset(const Vector3& offset, const Environment& world) const
{
    const Vector2 reach { world.GetSize().GetXY() * _eyeLimit };
    const f32 viewingDistance { world.GetPerspective() };
    return Vector3(Vector2::Clamp(offset.GetXY(), -reach, reach), std::max(offset._Z, (_closestDistance - 1.0f) * viewingDistance));
}

void RetroFuturaGUI::FishtankVR::followOtherScreens(Environment& world, const WindowScreen& screen)
{
    openScreenWindows(world);

    //The eye the main screen shows the room from now, eased and limited as there in the world's units. The main window sees
    //it from its leaning screen, so it is turned back into the level room around the line the window leans around
    const f32 scale { std::max(world.GetScale(), 0.001f) };
    const Vector3
        eyeOffset { world.GetEyeOffset() },
        inWindow { world.GetPosition() + Vector3(eyeOffset.GetXY(), world.GetPerspective() + eyeOffset._Z - world.GetPosition()._Z) },
        axisPoint { 0.0f, toWindow(Vector3(0.0f), screen)._Y, 0.0f },
        eye { (axisPoint + DeskPlacement::TiltBack(inWindow - axisPoint, _mainTilt) - world.GetPosition()) / scale };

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

void RetroFuturaGUI::FishtankVR::placeScreensWhenChanged(const WindowScreen& screen)
{
    const Screen* mainScreen { ScreenManager::GetScreen(screen._Name) };

    if(!mainScreen)
        return;

    std::string key { std::format("{}|{}", mainScreen->GetName(), _deskFileTime.time_since_epoch().count()) };

    for(const Screen& connected : ScreenManager::GetScreens())
        key += std::format("|{}@{},{} {}x{}", connected.GetName(), connected.GetRectangle()._Position._X, connected.GetRectangle()._Position._Y, connected.GetRectangle()._Size._X, connected.GetRectangle()._Size._Y);

    if(key == _placementKey)
        return;

    _placementKey = std::move(key);
    _placedScreens = DeskPlacement::Place(getShownDesk(), *mainScreen);
    const Vector3& mainUp { _placedScreens.front()._Up };
    _mainTilt = std::atan2(-mainUp._Z, mainUp._Y);
}

void RetroFuturaGUI::FishtankVR::openScreenWindows(Environment& world)
{
    if(!_window)
        return;

    //Those on screens no longer placed close first, the main screen being placed always
    std::erase_if(_otherScreens, [this](const std::unique_ptr<FishtankScreen>& otherScreen)
    {
        if(!otherScreen)
            return true;

        const auto placed { std::ranges::find(_placedScreens, otherScreen->GetScreenName(), &PlacedScreen::_Name) };
        return _placedScreens.end() == placed || !placed->_ShowsRoom;
    });

    for(uSize index { 1 }; index < _placedScreens.size(); ++index)
    {
        if(!_placedScreens[index]._ShowsRoom)
            continue;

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