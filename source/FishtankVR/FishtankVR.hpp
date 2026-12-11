#pragma once
#include "IncludeHelper.hpp"
#include "DeskLayout.hpp"
#include "DeskPlacement.hpp"
#include "FishtankScreen.hpp"
#include "HeadTracker.hpp"
#include "Environment.hpp"
#include "ScreenManager.hpp"
#include "WidgetReference.hpp"
#include <glm/glm.hpp>
#include <chrono>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace RetroFuturaGUI
{
    class IHierarchyNode;
    class Window;

    /// @brief Fishtank VR: one Environment of the scene seen from where the viewer's eyes are, so the screen turns
    ///        a window into a room. Move the head left and you see further around the right of what lies behind the
    ///        glass; come closer and you see more of the room. The widgets outside the world stay flat in front.
    ///        Reached by Scene::GetFishtankVR(). Where the eye comes from and how the desk is set up belong to the user, not
    ///        the app (DeskLayout): they are read from the [FishtankVR] sections of the window layout file, and read anew
    ///        when it changes. Without an eye, such as with no Wii Remote, the world eases back to how the scene shows it
    class FishtankVR final
    {
    public:
        /// @brief Sets the world, the Environment of the scene that follows the viewer's head, by its name. It needs a
        ///        perspective of its own (Environment::SetPerspective). None by default, so nothing moves
        void SetWorld(std::string_view name);

        /// @brief Returns the name of the Environment that follows the viewer's head. Empty while there is none
        const std::string& GetWorld() const;

        /// @brief Sets how far the eye may move away from the middle of the world on each side as a share of the world's size.
        ///        It keeps the edges of the room's backdrop out of sight. 0.6 by default
        void SetEyeLimit(const f32 limit);

        /// @brief Returns how far the eye may move away from the middle of the world on each side as a share of its size
        f32 GetEyeLimit() const;

        /// @brief Returns where the source puts the viewer's eye this frame in mm from the screen's middle. x right, y up, z
        ///        toward the viewer. Nothing while it shows none, and for the Mouse which has no mm
        const std::optional<glm::vec3>& GetEye() const;

        /// @brief Returns how far the head is turned left from facing the screen, in degrees, as the Wii Remote's MotionPlus
        ///        measures it. 0 without one
        f32 GetHeadTurn() const;

    private:
        friend class Scene; //builds it, and moves the eye after its own OnUpdate

        /// @brief The screen the window lies on, and where the window lies on it
        struct WindowScreen
        {
            std::string _Name {}; //the system's name for the screen
            ScreenRectangle _Rectangle {}; //where the screen lies on the desktop
            glm::vec2
                _Size { 0.0f }, //mm across and down its picture
                _WindowPosition { 0.0f }, //the top-left corner on the desktop, y running downward
                _WindowSize { 0.0f };
            f32 _PixelsPerMm { 1.0f };
        };

        FishtankVR(const IHierarchyNode& scene, Window* window);

        /// @brief Moves the world's eye to where the viewer's eyes are now, or eases it back without them
        void update();

        /// @brief Returns the world, looked up by its name the first time it is asked for
        Environment* findWorld();

        /// @brief Reads the desk from the window layout file when the file changed. Once a second at most
        void readDeskWhenChanged(const f32 elapsed);

        /// @brief Returns how far the eye is from where the world's perspective puts it, in pixels, by the desk's source
        ///        Nothing while the source shows no eye.
        std::optional<glm::vec3> findEyeOffset(const Environment& world);

        /// @brief The pointer over the window, as far from the screen as the world's own eye
        std::optional<glm::vec3> findMouseEyeOffset(const Environment& world) const;

        /// @brief Where the first connected Wii Remote puts the eye, in mm from the sensor bar's centre, along the bar's own axes
        std::optional<glm::vec3> findWiiRemoteEye();

        /// @brief A slow figure-of-eight, sideways and in depth, in mm from the screen's middle
        glm::vec3 getSimulatedEye() const;

        /// @brief Returns the screen holding the window's middle, with its size from the desk, else guessed from its scaling
        ///        Nothing when the window lies on none.
        std::optional<WindowScreen> findWindowScreen();

        /// @brief Returns where the sensor bar's centre lies, in mm from the main screen's middle: where the desk puts it, else
        ///        just past the middle of the screen's bottom or top edge
        glm::vec3 getSensorBarCentre(const WindowScreen& screen) const;

        /// @brief Turns a point around the vertical through the origin, the angle in radians turning the front (+z) toward the right (+x)
        static glm::vec3 turnAroundUp(const glm::vec3& point, const f32 angle);

        /// @brief Turns a point in mm from the screen's middle into the window's pixels, through the window's place on the screen
        static glm::vec3 toWindow(const glm::vec3& point, const WindowScreen& screen);

        /// @brief Turns an eye in mm from the screen's middle into pixels away from where the world's perspective puts it
        static glm::vec3 toEyeOffset(const glm::vec3& eye, const WindowScreen& screen, const Environment& world);

        /// @brief Turns a point in mm from the screen's middle into the world's own units
        static glm::vec3 toWorld(const glm::vec3& point, const WindowScreen& screen, const Environment& world);

        /// @brief Keeps the eye within the eye limit sideways, and some way in front of the screen
        glm::vec3 limitEyeOffset(const glm::vec3& offset, const Environment& world) const;

        /// @brief Opens a window on every other screen the desk has show the room, closes those no longer wanted, and has each
        ///        show the room through its screen from the eye the main screen shows it from
        void followOtherScreens(Environment& world, const WindowScreen& screen);

        /// @brief Stands the desk's screens anew when the desk, the main screen or the connected screens changed
        void placeScreensWhenChanged(const Screen& mainScreen);

        /// @brief Opens a window on each placed screen that has none yet, and closes those on screens no longer placed
        void openScreenWindows(Environment& world);

        static constexpr f32
            _holdTime { 0.3f }, //seconds the last eye stays after the source lost it
            _easeTime { 0.5f }, //seconds to ease from the scene's own eye to the viewer's and back
            _sensorBarGap { 15.0f }, //mm between the screen's edge and the sensor bar's centre
            _closestDistance { 0.2f }, //of the world's own viewing distance: the eye comes no closer to the screen
            _deskReadInterval { 1.0f }, //seconds between looks at whether the window layout file changed
            _simulatedPeriod { 12.0f }; //seconds for one figure-of-eight

        static constexpr glm::vec3
            _simulatedCenter { 0.0f, 0.0f, 600.0f }, //mm from the screen's middle
            _simulatedReach { 150.0f, 0.0f, 150.0f }; //mm the eye swings away from the center, sideways and in depth

        const IHierarchyNode& _scene;
        Window* _window { nullptr };
        std::string _worldName {};
        WidgetReference<Environment> _world {};
        f32 _eyeLimit { 0.6f };

        DeskLayout _desk {};
        std::filesystem::file_time_type _deskFileTime {};
        f32 _sinceDeskRead { _deskReadInterval }; //seconds so the first update reads it

        HeadTracker _headTracker {};
        std::optional<u32> _wiiRemoteId {};
        std::chrono::steady_clock::time_point
            _start { std::chrono::steady_clock::now() },
            _lastUpdate { _start };
        glm::vec3 _eyeOffset { 0.0f }; //pixels; the last one seen
        std::optional<glm::vec3> _eye {}; //mm from the screen's middle this frame
        f32
            _sinceSeen { _holdTime }, //seconds since the source last showed an eye
            _presence { 0.0f }; //0 the scene's own eye to 1 the viewer's
        bool _isWorldMissingReported { false };
        std::vector<std::string> _guessedScreens {}; //reported once each

        std::vector<PlacedScreen> _placedScreens {}; //the main screen first
        std::string _placementKey {}; //what they were placed for: the desk's file time, the main screen and the connected ones
        std::vector<std::unique_ptr<FishtankScreen>> _otherScreens {};
    };
}