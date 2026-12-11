#pragma once
#include "IncludeHelper.hpp"
#include <glm/glm.hpp>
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

    /// @brief One screen as the user set it up on the desk: its size, for a monitor that reports it wrongly or not at all, and
    ///        for the screens that show the room besides the main one, where it stands against the one it is attached to
    struct DeskScreen
    {
        std::string
            _Name {}, //the system's name for it, such as \\.\DISPLAY1
            _AttachedTo {}; //the screen it stands against. Empty for the main screen
        f32
            _DiagonalSize { 0.0f }, //inches. 0 while it isn't set
            _AspectRatio { 0.0f }, //width over height. 0 takes the monitor's resolution
            _Offset { 0.0f }, //mm it is moved along the edge from where Align puts it. Right or up is positive
            _Angle { 0.0f }, //degrees it turns toward the viewer around the edge it shares. 0 is flat
            _Gap { 0.0f }, //mm from the attached screen's picture to that edge, along the attached screen
            _SideGap { 0.0f }; //mm from that edge to this screen's picture, along this screen
        DeskSide _Side { DeskSide::Right };
        DeskAlign _Align { DeskAlign::Center };
        bool _ShowsRoom { false };
    };

    /// @brief The viewer's desk, as Fishtank VR needs it. where the eye comes from, the sensor bar, where the eyes sit on the
    ///        head and the screens' sizes. It is the user's, not the app's, so it lives in the [FishtankVR] sections of the
    ///        window layout file (Window::GetLayoutFile), shared by every scene
    struct DeskLayout
    {
        FishtankSource _Source { FishtankSource::WiiRemote };
        SensorBarSide _SensorBarSide { SensorBarSide::Bottom };
        f32 _SensorBarWidth { 200.0f }; //mm between the centres of the bar's two LED groups
        std::optional<glm::vec3> _SensorBarPosition {}; //mm from the main screen's middle to the bar's centre. Nothing: along its SensorBarSide
        f32 _SensorBarAngle { 0.0f }; //degrees the bar's front is turned to the right, as toward a screen on the right. 0 faces out of the main screen
        glm::vec3 _EyeOffset { 0.0f, -70.0f, 40.0f }; //mm from the Wii Remote's camera to the point between the eyes: x right, y up, z away from the screen
        std::vector<DeskScreen> _Screens {};

        /// @brief Reads the desk from the [FishtankVR] sections of a layout file's text. What they leave out keeps its default
        static DeskLayout Read(std::string_view text);

        /// @brief Returns the screen's picture size in mm, across and down as it is turned now, from the size the user set for
        ///        it. Nothing while none is set
        std::optional<glm::vec2> FindSize(std::string_view name, const glm::ivec2& pixelSize) const;

        /// @brief Returns how the user set up the screen, or nullptr when the file doesn't name it
        const DeskScreen* FindScreen(std::string_view name) const;

    private:
        /// @brief Takes one line of a screen's section
        static void readScreenLine(DeskScreen& screen, std::string_view key, std::string_view value);

        /// @brief Returns a vector written as x,y,z. Nothing when it isn't three numbers
        static std::optional<glm::vec3> readVector(std::string_view value);

        /// @brief Returns a number. Nothing when it isn't one
        static std::optional<f32> readNumber(std::string_view value);
    };
}