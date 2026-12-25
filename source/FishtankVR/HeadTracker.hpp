#pragma once
#include "IncludeHelper.hpp"
#include "Vector3.hpp"
#include "Vector2.hpp"
#include <chrono>
#include <optional>

namespace PlatformBridge
{
    struct WiiRemote;
}

namespace RetroFuturaGUI
{
    /// @brief Works out where the viewer's eyes are from a Wii Remote worn on the head, pointing at a sensor bar at the screen.
    ///        The eye is in mm from the bar's centre: x right, y up, z out of the bar's front. Two dots can't tell a turned head
    ///        from a moved one, so the head's heading is set once, when the bar is first seen or the Wii Remote's A is pressed,
    ///        by taking the head to face the bar squarely then. A MotionPlus turns it from there. Without MotionPlus, turning the head
    ///        afterwards reads as moving it sideways
    class HeadTracker final
    {
    public:
        /// @brief Reads the Wii Remote's dots and sensors of this frame. Once a frame
        /// @param sensorBarWidth mm between the centres of the bar's two LED groups
        /// @param eyeOffset mm from the Wii Remote's camera to the point between the eyes. x right, y up, z away from the screen
        /// @return The eye, smoothed. Nothing while the camera doesn't see two dots
        std::optional<Vector3> Update(const PlatformBridge::WiiRemote& wiiRemote, const f32 sensorBarWidth, const Vector3& eyeOffset);

        /// @brief Forgets the head's heading and the smoothing, as for another Wii Remote
        void Reset();

        /// @brief Returns how far the head is turned left from facing the bar squarely, in degrees
        f32 GetTurn() const;

    private:
        /// @brief Where the Wii Remote is, in mm from the bar's centre, and how it is turned, from the two dots its camera sees
        struct Pose
        {
            Vector3 _Position { 0.0f };
            f32
                _Yaw { 0.0f }, //radians, turned left positive
                _Pitch { 0.0f }, //radians, tipped up positive
                _Roll { 0.0f }; //radians, counterclockwise as the viewer sees it positive
        };

        /// @brief What the camera's two dots tell of the bar, before the head's heading is known
        struct Sighting
        {
            Vector2 _Middle { 0.0f }; //radians right of and above where the Wii Remote points as the camera sees it
            f32
                _SeenBearing { 0.0f }, //radians right of where the head points, the head's roll taken out
                _Elevation { 0.0f }, //radians below the head's level
                _Distance { 0.0f }, //mm from the bar
                _Pitch { 0.0f }, //radians the head is tipped up, from gravity
                _Roll { 0.0f }; //radians counterclockwise as the viewer sees it
        };

        /// @brief Adds up the MotionPlus' turn around the vertical since the frame before, less its zero error, easing back
        ///        toward facing the bar while the head moves. While the dots stand still the head doesn't turn. Then the heading
        ///        stays, and what the MotionPlus reads is its zero error
        void followYaw(const PlatformBridge::WiiRemote& wiiRemote, const std::optional<Sighting>& sighting, const f32 elapsed);

        /// @brief Whether the dots' middle has stood still a while, so the head neither turns nor moves
        bool isHeadStill(const std::optional<Sighting>& sighting, const f32 elapsed);

        /// @brief Reads the bar from the camera's first two dots. Nothing while it sees fewer
        static std::optional<Sighting> findSighting(const PlatformBridge::WiiRemote& wiiRemote, const f32 sensorBarWidth);

        /// @brief Finds the Wii Remote's pose from what the camera sees of the bar. Sets the head's heading first when it isn't
        ///        set yet or A was pressed, the head facing the bar squarely
        std::optional<Pose> findPose(const PlatformBridge::WiiRemote& wiiRemote, const Sighting& sighting);

        /// @brief Smooths the eye with a One-Euro filter: hard while the head is still, hardly at all while it moves fast, so
        ///        it neither shakes at rest nor lags behind a quick move
        Vector3 smooth(const Vector3& eye, const f32 elapsed);

        /// @brief The share of the way a low-pass filter moves toward a new value after elapsed seconds, at a cutoff in Hz
        static f32 getSmoothingFactor(const f32 cutoff, const f32 elapsed);

        static constexpr f32
            _cameraFieldOfView { 0.7156f }, //radians across the camera's view, 41 degrees
            _cameraAspect { 0.75f }, //the view's height to its width
            _minimumCutoff { 0.8f }, //Hz the eye is smoothed at while the head is still
            _speedCutoff { 0.02f }, //Hz added per mm/s the head moves
            _speedSmoothingCutoff { 1.0f }, //Hz the head's speed is smoothed at
            _longestFrame { 0.25f }, //seconds; a longer gap counts as this long for the smoothing
            _longestTurnFrame { 1.0f }, //seconds of a frame PlatformBridge counts the MotionPlus' turn over at most
            _yawEaseTime { 15.0f }, //seconds of moving for the heading to ease most of the way back toward facing the bar
            _stillAngle { 0.01f }, //radians, about half a degree. The dots' middle moving less counts as still, a head's sway included
            _stillWindow { 0.5f }, //seconds the dots stay that still before the head counts as still
            _turnErrorLearnTime { 2.0f }; //seconds the MotionPlus' zero error is averaged over while the head is still

        std::chrono::steady_clock::time_point _lastUpdate {};
        Vector3
            _smoothedEye { 0.0f },
            _smoothedSpeed { 0.0f }; //mm per second
        Vector2 _stillMiddle { 0.0f }; //where the dots' middle came to rest as the camera sees it
        f32
            _yaw { 0.0f }, //radians the head is turned left from facing the bar squarely
            _turnError { 0.0f }, //degrees per second the MotionPlus reads around the vertical while the head is still
            _stillTime { 0.0f }, //seconds the dots' middle has stayed at rest
            _sinceSeen { 0.0f }; //seconds since the dots were last seen
        bool
            _isStarted { false },
            _isHeadingSet { false },
            _hasSmoothedEye { false };
    };
}