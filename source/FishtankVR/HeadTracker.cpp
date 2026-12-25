#include "HeadTracker.hpp"
#include "Controllers.hpp"
#include "Math.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

std::optional<RetroFuturaGUI::Vector3> RetroFuturaGUI::HeadTracker::Update(const PlatformBridge::WiiRemote& wiiRemote, const f32 sensorBarWidth, const Vector3& eyeOffset)
{
    const std::chrono::steady_clock::time_point now { std::chrono::steady_clock::now() };
    const f32
        sinceUpdate { _isStarted ? std::max(std::chrono::duration<f32>(now - _lastUpdate).count(), 0.001f) : 1.0f / 60.0f },
        elapsed { std::min(sinceUpdate, _longestFrame) },
        turnElapsed { std::min(sinceUpdate, _longestTurnFrame) }; //as long as PlatformBridge counts the MotionPlus' turn over.
    _lastUpdate = now;
    _isStarted = true;

    const std::optional<Sighting> sighting { findSighting(wiiRemote, sensorBarWidth) };
    followYaw(wiiRemote, sighting, turnElapsed);

    if(!sighting)
    {
        _sinceSeen += elapsed;

        //Seen again after a while, the eye starts where it is then rather than sliding over from where it was lost
        if(_longestFrame < _sinceSeen)
            _hasSmoothedEye = false;

        return std::nullopt;
    }

    _sinceSeen = 0.0f;
    const std::optional<Pose> pose { findPose(wiiRemote, *sighting) };

    //The eyes sit at the offset from the Wii Remote turned with the head
    const Vector3 degrees { Math::RadiansToDegrees(Vector3(pose->_Pitch, pose->_Yaw, pose->_Roll)) };
    const Matrix4 turn
    {
        Matrix4::Rotation(Vector3(0.0f, degrees._Y, 0.0f))
        * Matrix4::Rotation(Vector3(degrees._X, 0.0f, 0.0f))
        * Matrix4::Rotation(Vector3(0.0f, 0.0f, degrees._Z))
    };

    return smooth(pose->_Position + turn.GetMatrix3() * eyeOffset, elapsed);
}

void RetroFuturaGUI::HeadTracker::Reset()
{
    _yaw = 0.0f;
    _turnError = 0.0f;
    _stillTime = 0.0f;
    _sinceSeen = 0.0f;
    _isStarted = false;
    _isHeadingSet = false;
    _hasSmoothedEye = false;
}

f32 RetroFuturaGUI::HeadTracker::GetTurn() const
{
    return Math::RadiansToDegrees(_yaw);
}

void RetroFuturaGUI::HeadTracker::followYaw(const PlatformBridge::WiiRemote& wiiRemote, const std::optional<Sighting>& sighting, const f32 elapsed)
{
    //Kept as it is, without one: a heading set once stays
    if(!wiiRemote._HasMotionPlus)
        return;

    const f32 turningSpeed { wiiRemote._Turned._Z / elapsed }; //degrees per second

    //While the dots stand still the head doesn't turn, so what the MotionPlus reads then is its zero error. The heading stays
    if(isHeadStill(sighting, elapsed))
    {
        _turnError += (turningSpeed - _turnError) * std::min(elapsed / _turnErrorLearnTime, 1.0f);
        return;
    }

    //Adding up turns gathers errors too: turns too slow to tell from standing still, the zero error left over. So while the
    //head moves the heading eases back toward facing the bar, slowly enough that a turn held for a while stays
    _yaw += Math::DegreesToRadians((turningSpeed - _turnError) * elapsed);
    _yaw *= std::exp(-elapsed / _yawEaseTime);
}

bool RetroFuturaGUI::HeadTracker::isHeadStill(const std::optional<Sighting>& sighting, const f32 elapsed)
{
    //Without the dots nothing tells, so the MotionPlus counts
    if(!sighting)
    {
        _stillTime = 0.0f;
        return false;
    }

    //Still once the dots' middle stays this close to where it came to rest, for a while
    if(_stillAngle < (sighting->_Middle - _stillMiddle).GetLength())
    {
        _stillMiddle = sighting->_Middle;
        _stillTime = 0.0f;
        return false;
    }

    _stillTime += elapsed;
    return _stillWindow <= _stillTime;
}

std::optional<RetroFuturaGUI::HeadTracker::Sighting> RetroFuturaGUI::HeadTracker::findSighting(const PlatformBridge::WiiRemote& wiiRemote, const f32 sensorBarWidth)
{
    //The first two dots the camera sees, as angles right of and above where the Wii Remote points
    std::array<Vector2, 2> dots {};
    uSize dotCount { 0 };

    for(const PlatformBridge::WiiRemoteInfraredDot& dot : wiiRemote._InfraredDots)
    {
        if(!dot._IsSeen || dots.size() <= dotCount)
            continue;

        dots[dotCount++] = Vector2((dot._X - 0.5f) * _cameraFieldOfView, (dot._Y - 0.5f) * _cameraFieldOfView * _cameraAspect);
    }

    if(dots.size() != dotCount)
        return std::nullopt;

    Vector2 between { dots[1] - dots[0] };

    if(0.0f > between._X)
        between = -between;

    const f32 spread { between.GetLength() };

    if(0.0f >= spread)
        return std::nullopt;

    //The bar is level, so the line between the dots shows how far the head is rolled. Their middle, turned back by that, is
    //the bar's bearing as seen from a level head
    const PlatformBridge::WiiRemoteVector& up { wiiRemote._Acceleration };
    const f32
        dotRoll { std::atan2(between._Y, between._X) },
        pitch { std::atan2(up._Y, std::hypot(up._X, up._Z)) }, //from gravity
        distance { 0.5f * sensorBarWidth / std::tan(0.5f * spread) }; //the dots' spread is the bar's width seen from there
    const Vector2 middle { 0.5f * (dots[0] + dots[1]) };

    return Sighting
    {
        ._Middle = middle,
        ._SeenBearing = std::cos(-dotRoll) * middle._X - std::sin(-dotRoll) * middle._Y, //right of where the head points
        ._Elevation = std::sin(-dotRoll) * middle._X + std::cos(-dotRoll) * middle._Y + pitch, //one tipped up sees it lower
        ._Distance = distance,
        ._Pitch = pitch,
        ._Roll = -dotRoll //the picture turns against the head
    };
}

std::optional<RetroFuturaGUI::HeadTracker::Pose> RetroFuturaGUI::HeadTracker::findPose(const PlatformBridge::WiiRemote& wiiRemote, const Sighting& sighting)
{
    const f32 horizontalDistance { sighting._Distance * std::cos(sighting._Elevation) };

    //The heading is set once, the head taken to face the bar squarely then: when the bar is first seen, and anew when A is
    //pressed. From then on the MotionPlus turns it
    const bool isAPressed { PlatformBridge::ControllerButtonState::Pressed == PlatformBridge::Controllers::GetWiiRemoteButtonState(wiiRemote._Id, PlatformBridge::WiiRemoteButton::A) };

    if(!_isHeadingSet || isAPressed)
    {
        _yaw = 0.0f;
        _isHeadingSet = true;
    }

    //A head turned left sees the bar further right. The bar seen right of straight ahead means the head is left of it
    const f32 bearing { sighting._SeenBearing - _yaw };

    return Pose
    {
        ._Position = Vector3(-std::sin(bearing) * horizontalDistance, -std::sin(sighting._Elevation) * sighting._Distance, std::cos(bearing) * horizontalDistance),
        ._Yaw = _yaw,
        ._Pitch = sighting._Pitch,
        ._Roll = sighting._Roll
    };
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::HeadTracker::smooth(const Vector3& eye, const f32 elapsed)
{
    if(!_hasSmoothedEye)
    {
        _smoothedEye = eye;
        _smoothedSpeed = Vector3(0.0f);
        _hasSmoothedEye = true;
        return eye;
    }

    const Vector3 speed { (eye - _smoothedEye) / elapsed };
    _smoothedSpeed = Vector3::Interpolate(_smoothedSpeed, speed, getSmoothingFactor(_speedSmoothingCutoff, elapsed));
    const f32 cutoff { _minimumCutoff + _speedCutoff * _smoothedSpeed.GetLength() };
    _smoothedEye = Vector3::Interpolate(_smoothedEye, eye, getSmoothingFactor(cutoff, elapsed));
    return _smoothedEye;
}

f32 RetroFuturaGUI::HeadTracker::getSmoothingFactor(const f32 cutoff, const f32 elapsed)
{
    const f32 timeConstant { 1.0f / (2.0f * std::numbers::pi_v<f32> * cutoff) };
    return 1.0f / (1.0f + timeConstant / elapsed);
}