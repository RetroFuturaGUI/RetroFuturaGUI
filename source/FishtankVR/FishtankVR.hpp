#pragma once
#include "IncludeHelper.hpp"
#include "DeskLayout.hpp"
#include "DeskPlacement.hpp"
#include "FishtankScreen.hpp"
#include "HeadTracker.hpp"
#include "Environment.hpp"
#include "ScreenManager.hpp"
#include "WidgetReference.hpp"
#include "Controllers.hpp"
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

        /// @brief Returns the desk as the settings file holds it, an older file's screens given places of their own as they stood against the window's screen
        DeskLayout GetDesk() const;

        /// @brief Writes the desk into the [FishtankVR] sections of the window layout file and stands the screens by it at once. Each connected
        ///        screen it names keeps the resolution and orientation the system shows now. Returns whether the file could be written
        bool SaveDesk(const DeskLayout& desk);

        /// @brief Opens the screen settings over the scene's window. The desk shown in 3D, the room seen through every screen,
        ///        and the fields of the screens and the tracker. OK writes the desk into the window layout file (SaveDesk)
        /// @bechaml slot
        void OpenSettings();

    private:
        friend class Scene; //builds it, and moves the eye after its own OnUpdate
        friend class FishtankSettings; //shows the room through its preview's screens, in the world's units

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

        /// @brief Once a run, a moment after the first scene with Fishtank VR shows. Opens the screen settings when the file
        ///        names no screen yet, else warns when the connected screens no longer match it, offering the settings
        void checkSetupOnce(const f32 elapsed);

        /// @brief Returns a line for each difference between the saved screens and the connected ones. One that shows the room
        ///        and isn't connected. A new one, and one whose resolution or orientation changed. Empty while they match
        std::string describeScreenChanges() const;

        /// @brief Returns the desk the screens and the tracker go by: the screen settings' unsaved one while they show one, else the saved one
        const DeskLayout& getShownDesk() const;

        /// @brief Has the screens and the tracker go by the desk until it is taken back with nullptr, the saved one then. The
        ///        screen settings show theirs this way while they are open
        void showDesk(const DeskLayout* desk);

        /// @brief Returns the Wii Remote that tracks the head: the one showing the desk's player number, else the first connected. nullptr while none is
        const PlatformBridge::Controller* findTrackingController() const;

        /// @brief Returns the window layout file's path. Empty while the window layout file is switched off
        static std::filesystem::path getLayoutPath();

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

        /// @brief Returns where the sensor bar's centre lies in desk space: where the desk puts it, else below the main screen's box
        glm::vec3 getSensorBarCentre() const;

        /// @brief Turns a point in mm from the screen's middle into the window's pixels, through the window's place on the screen
        static glm::vec3 toWindow(const glm::vec3& point, const WindowScreen& screen);

        /// @brief Turns an eye in desk space into pixels away from where the world's perspective puts it, as seen from the main
        ///        screen's picture, which leans back by its tilt
        glm::vec3 toEyeOffset(const glm::vec3& eye, const WindowScreen& screen, const Environment& world) const;

        /// @brief Turns a point in mm from the screen's middle into the world's own units
        static glm::vec3 toWorld(const glm::vec3& point, const WindowScreen& screen, const Environment& world);

        /// @brief Keeps the eye within the eye limit sideways, and some way in front of the screen
        glm::vec3 limitEyeOffset(const glm::vec3& offset, const Environment& world) const;

        /// @brief Opens a window on every other screen the desk has show the room, closes those no longer wanted, and has each
        ///        show the room through its screen from the eye the main screen shows it from
        void followOtherScreens(Environment& world, const WindowScreen& screen);

        /// @brief Stands the desk's screens anew when the desk, the window's screen or the connected screens changed. The window's
        ///        screen is the main one
        void placeScreensWhenChanged(const WindowScreen& screen);

        /// @brief Opens a window on each placed screen that shows the room and has none yet, and closes those on screens no
        ///        longer placed or showing it
        void openScreenWindows(Environment& world);

        static constexpr f32
            _holdTime { 0.3f }, //seconds the last eye stays after the source lost it
            _easeTime { 0.5f }, //seconds to ease from the scene's own eye to the viewer's and back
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
        std::optional<DeskLayout> _shownDesk {}; //the screen settings' unsaved desk, while they are open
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
        f32 _sinceShown { 0.0f }; //seconds the scene has updated, until the setup is checked
        inline static bool _isSetupChecked { false }; //once a run, by whichever scene with Fishtank VR shows first
        static constexpr f32 _setupCheckDelay { 1.0f };
        std::vector<std::string> _guessedScreens {}; //reported once each

        std::vector<PlacedScreen> _placedScreens {}; //the main screen first
        std::string _placementKey {}; //what they were placed for: the desk's file time, the main screen and the connected ones
        f32 _mainTilt { 0.0f }; //radians the main screen's picture leans back. The room stays level, so the main window shows it turned against it
        std::vector<std::unique_ptr<FishtankScreen>> _otherScreens {};
    };
}