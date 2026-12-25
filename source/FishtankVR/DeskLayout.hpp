#pragma once
#include "IncludeHelper.hpp"
#include "ScreenManager.hpp"
#include "IntVector2.hpp"
#include "Vector4.hpp"
#include "Vector3.hpp"
#include "Vector2.hpp"
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace RetroFuturaGUI
{
    /// @brief Where Fishtank VR takes the viewer's eye from
    enum class FishtankSource : u32
    {
        WiiRemote, //worn on the head, pointing at a sensor bar at the screen
        Mouse,     //the pointer over the window, at the scene's own viewing distance
        Simulated  //a slow figure-of-eight, sideways and in depth
    };

    /// @brief Which edge of its screen the sensor bar lies along
    enum class SensorBarSide : u32
    {
        Bottom,
        Top
    };

    /// @brief Which edge of the screen it is attached to a screen joins
    enum class DeskSide : u32
    {
        Right,
        Left,
        Above,
        Below
    };

    /// @brief Where along that edge it sits: Bottom, Top or Center beside a screen, Left, Right or Center above or below one.
    ///        The named edges line up
    enum class DeskAlign : u32
    {
        Center,
        Bottom,
        Top,
        Left,
        Right
    };

    /// @brief How an older settings file stood a screen. Against another one, turned around the edge they share. It is only
    ///        read, and turned into a place of the screen's own (DeskPlacement::Convert)
    struct DeskAttachment
    {
        std::string _AttachedTo {}; //the screen it stands against. Empty for the main screen
        f32
            _Offset { 0.0f }, //mm it is moved along the edge from where Align puts it. Right or up is positive
            _Angle { 0.0f }, //degrees it turns toward the viewer around the edge it shares. 0 is flat
            _Gap { 0.0f }, //mm from the attached screen's picture to that edge, along the attached screen
            _SideGap { 0.0f }; //mm from that edge to this screen's picture, along this screen
        DeskSide _Side { DeskSide::Right };
        DeskAlign _Align { DeskAlign::Center };
    };

    /// @brief One screen as the user set it up on the desk. Its housing is a box with the picture on its front face, standing
    ///        where the real one stands. Its size is set for a monitor that reports it wrongly or not at all
    struct DeskScreen
    {
        std::string _Name {}; //the system's name for it, such as \\.\DISPLAY1
        std::optional<Vector3> _Position {}; //mm from the middle of the main screen's picture to the middle of its box. Nothing: where the system's display layout puts it
        Vector4 _Frame { 10.0f }; //mm of housing past the picture: left, right, top, bottom, as the box stands in Landscape
        IntVector2 _Resolution { 0 }; //pixels across and down when it was set up. 0 while unknown
        f32
            _DiagonalSize { 0.0f }, //inches of the picture. 0 while it isn't set
            _AspectRatio { 0.0f }, //width over height of the picture. 0 takes the monitor's resolution
            _Depth { 30.0f }, //mm from the front of the box to its back
            _Angle { 0.0f }, //degrees the front is turned to the right, seen from above
            _Tilt { 0.0f }; //degrees the top leans back, away from the viewer
        std::optional<ScreenOrientation>
            _Rotation {}, //how the box stands. Nothing: as the system turns the picture. The picture itself always stays upright
            _Orientation {}; //how the system turned the picture when it was set up
        std::optional<DeskAttachment> _Attachment {}; //an older file's way of standing it. Nothing once it has a place of its own
        bool _ShowsRoom { false };

        /// @brief Returns a screen of that name with every field at its default.
        static DeskScreen Named(std::string_view name);
    };

    /// @brief The viewer's desk, as Fishtank VR needs it. Where the eye comes from, the sensor bar, where the eyes sit on the
    ///        head and the screens. It is the user's, not the app's, so it lives in the [FishtankVR] sections of the window
    ///        layout file (Window::GetLayoutFile), shared by every scene. Desk space is mm from the middle of the main screen's
    ///        picture, x right, y straight up and z toward the viewer.
    struct DeskLayout
    {
        FishtankSource _Source { FishtankSource::WiiRemote };
        std::optional<SensorBarSide> _SensorBarSide {}; //an older file's: the bar past the middle of the main screen picture's bottom or top edge
        f32
            _SensorBarWidth { 200.0f }, //mm between the centres of the bar's two LED groups
            _SensorBarAngle { 0.0f }, //degrees the bar's front is turned to the right, as toward a screen on the right. 0 faces out of the main screen
            _SensorBarTilt { 0.0f }; //degrees the bar's front is turned up, toward a face above it
        std::optional<Vector3> _SensorBarPosition {}; //mm in desk space to the bar's centre. Nothing: below the middle of the main screen's box
        Vector3 _EyeOffset { 0.0f, -70.0f, 40.0f }; //mm from the Wii Remote's camera to the point between the eyes: x right, y up, z away from the screen
        u32 _WiiRemotePlayer { 0 }; //the player number the Wii Remote that tracks the head shows on its LEDs. 0: the first one connected
        std::vector<DeskScreen> _Screens {};

        /// @brief Reads the desk from the [FishtankVR] sections of a layout file's text. What they leave out keeps its default.
        static DeskLayout Read(std::string_view text);

        /// @brief Returns the layout file's text with its [FishtankVR] sections replaced by the desk, at its end. Every other
        ///        section stays as it was. A field at its default isn't written
        static std::string Write(std::string_view text, const DeskLayout& desk);

        /// @brief Returns the screen's picture size in mm, across and down as it is turned now, from the size the user set for
        ///        it. Nothing while none is set
        std::optional<Vector2> FindSize(std::string_view name, const IntVector2& pixelSize) const;

        /// @brief Returns how the user set up the screen, or nullptr when the file doesn't name it
        const DeskScreen* FindScreen(std::string_view name) const;

    private:
        /// @brief Takes one line of a screen's section
        static void readScreenLine(DeskScreen& screen, std::string_view key, std::string_view value);

        /// @brief Returns the screen's older way of standing, made the first time one of its keys is read
        static DeskAttachment& attachmentOf(DeskScreen& screen);

        /// @brief Writes one screen's section
        static std::string writeScreen(const DeskScreen& screen);

        /// @brief Returns an orientation by its name. Nothing when it names none
        static std::optional<ScreenOrientation> readOrientation(std::string_view value);

        /// @brief Returns the name an orientation is written as
        static std::string_view getOrientationName(const ScreenOrientation orientation);

        /// @brief Returns a Vector2, Vector3 or Vector4 written as numbers between commas. Nothing when it isn't one number per axis
        template<typename VectorType>
        static std::optional<VectorType> readVector(std::string_view value);

        /// @brief Returns a vector as numbers between commas.
        template<typename VectorType>
        static std::string writeVector(const VectorType& vector);

        /// @brief Returns a number. Nothing when it isn't one
        static std::optional<f32> readNumber(std::string_view value);

        static constexpr std::string_view
            _deskHeader { "[FishtankVR]" },
            _screenHeader { "[FishtankVR][" };

    public:
        static constexpr u32 _wiiRemotePlayerCount { 4 }; //the player numbers a Wii Remote's LEDs show
    };
}