#pragma once
#include "IncludeHelper.hpp"
#include "DeskLayout.hpp"
#include "ScreenManager.hpp"
#include "Vector4.hpp"
#include "Vector3.hpp"
#include "Vector2.hpp"
#include <string>
#include <vector>

namespace RetroFuturaGUI
{
    /// @brief A screen as it stands on the desk, in desk space (mm from the middle of the main screen's picture: x right, y up,
    ///        z toward the viewer). Its picture lies on the front face of its box, the housing
    struct PlacedScreen
    {
        std::string _Name {};
        Vector3
            _LowerLeft { 0.0f }, //of the picture
            _Right { 1.0f, 0.0f, 0.0f }, //along its width
            _Up { 0.0f, 1.0f, 0.0f }; //along its height
        Vector2 _Size { 0.0f }; //mm across and down the picture
        Vector4 _Frame { 0.0f }; //in mm (left, right, top, bottom)
        f32 _Depth { 0.0f }; //Monitor thiccness in mm
        bool _ShowsRoom { false };

        Vector3 GetLowerRight() const { return _LowerLeft + _Right * _Size._X; }
        Vector3 GetUpperLeft() const { return _LowerLeft + _Up * _Size._Y; }

        /// @brief The way it faces, toward the viewer.
        Vector3 GetFacing() const { return _Right.CrossProduct(_Up).GetNormalized(); }

        /// @brief The box's size in mm (across, down and deep)
        Vector3 GetBoxSize() const { return Vector3(_Size._X + _Frame._X + _Frame._Y, _Size._Y + _Frame._Z + _Frame._W, _Depth); }

        /// @brief The middle of the box, which lies behind the picture's middle by half its depth, and off it where opposite frames differ
        Vector3 GetBoxMiddle() const { return _LowerLeft + getPictureToBoxMiddle(); }

        /// @brief Moves the box, and the picture with it, so its middle lies there.
        void MoveBoxMiddleTo(const Vector3& middle) { _LowerLeft = middle - getPictureToBoxMiddle(); }

    private:
        Vector3 getPictureToBoxMiddle() const
        {
            return _Right * (0.5f * (_Size._X + _Frame._Y - _Frame._X)) + _Up * (0.5f * (_Size._Y + _Frame._Z - _Frame._W)) - GetFacing() * (0.5f * _Depth);
        }
    };

    /// @brief Stands the screens of the desk where they are. The main screen's picture is centered on the origin, every other
    ///        screen's box stands where its Position, Angle and Tilt put it, or where the system's display layout does
    class DeskPlacement final
    {
    public:
        DeskPlacement() = delete;

        /// @brief Returns the screen's picture size in mm, across and down: the user's, else the monitor's own report, else guessed
        ///        at 96 dpi by its scaling, which isGuessed tells
        static Vector2 GetSize(const DeskLayout& desk, const Screen& screen, bool& isGuessed);

        /// @brief Places every connected screen, the main one first. A screen the desk gives no place of its own stands as the
        ///        system's display layout puts it. beside its neighbour on the desktop, fronts flush and boxes touching
        static std::vector<PlacedScreen> Place(const DeskLayout& desk, const Screen& mainScreen);

        /// @brief Returns the desk with an older file's screens, those standing against another one, given places of their own
        ///        where they stood, and the gaps between their pictures made frames. Its sensor bar side becomes a position.
        ///        Screens that aren't connected keep their old way
        static DeskLayout Convert(const DeskLayout& desk, const Screen& mainScreen);

        /// @brief Returns the desk converted, with every connected screen named and each one besides the main one given the place
        ///        it stands at now, and the sensor bar its position. What the screen settings show and write, so a screen that stood
        ///        as the system's layout put it stays there when the layout changes
        static DeskLayout PinScreens(const DeskLayout& desk, const Screen& mainScreen);

        /// @brief Returns the desk with every connected screen standing as the system's display layout puts it, pinned there:
        ///        flat, fronts flush, boxes touching. Sizes, frames, rotations and the tracker stay
        static DeskLayout ArrangeAsTheSystem(const DeskLayout& desk, const Screen& mainScreen);

        /// @brief Returns where the sensor bar's centre lies in desk space. Where the desk puts it, else 15 mm below the middle
        ///        of the main screen's box
        static Vector3 GetSensorBarCentre(const DeskLayout& desk, const PlacedScreen& mainScreen);

        /// @brief Turns a point around the vertical through the origin, the angle in radians turning the front (+z) toward the right (+x)
        static Vector3 TurnAroundUp(const Vector3& point, const f32 angle);

        /// @brief Turns a point around the x axis, the angle in radians leaning the top (+y) back and turning the front (+z) up
        static Vector3 TiltBack(const Vector3& point, const f32 angle);

    private:
        /// @brief Places the main screen, its picture centered on the origin and tilted, and every connected screen the desk gives Position, by it
        static std::vector<PlacedScreen> placeOwnPlaces(const DeskLayout& desk, const Screen& mainScreen);

        /// @brief Returns the screen's box, picture and frame sized, its axes turned by the angle and tilt in degrees, its
        ///        picture's lower-left corner still at the origin
        static PlacedScreen standUp(const DeskLayout& desk, const Screen& screen, const f32 angle, const f32 tilt);

        /// @brief Returns the screen's box, picture and frame sized, along the given axes, its picture's lower-left corner still at the origin
        static PlacedScreen standUp(const DeskLayout& desk, const Screen& screen, const Vector3& right, const Vector3& up);

        /// @brief Places each connected screen not placed yet beside its nearest placed neighbour on the desktop, the nearest first
        static void placeAsTheSystem(const DeskLayout& desk, std::vector<PlacedScreen>& placed);

        /// @brief Stands the screen beside its neighbour as the desktop has them: along the neighbour's axes, fronts flush, boxes
        ///        touching, lined up along their shared edge as the desktop lines them up
        static PlacedScreen placeBeside(const DeskLayout& desk, const Screen& screen, const PlacedScreen& neighbour, const Screen& neighbourScreen);

        /// @brief Returns how many pixels lie between two rectangles on the desktop, across plus down. 0 when they touch or overlap
        static i32 getDesktopGap(const ScreenRectangle& first, const ScreenRectangle& second);

        /// @brief Returns the frame as the box stands, from the frame as it stands in Landscape
        static Vector4 turnFrame(const Vector4& frame, const ScreenOrientation rotation);

        /// @brief Returns which edge of the frame as it stands in Landscape (left, right, top, bottom: 0 to 3) stands where the
        ///        given edge does after the rotation
        static uSize getLandscapeEdge(const uSize standingEdge, const ScreenOrientation rotation);

        /// @brief Returns how the screen's box stands as the desk turns it. The system turns its picture otherwisw
        static ScreenOrientation getRotation(const DeskLayout& desk, const Screen& screen);

        /// @brief Writes the place of a screen whose picture stands where the placed one's does into the screen (Position, Angle, Tilt)
        static void takePose(const PlacedScreen& placed, DeskScreen& screen);

        /// @brief Returns the desk's screen of that name, added with its defaults when the desk doesn't name it
        static DeskScreen& findOrAddScreen(DeskLayout& desk, std::string_view name);

        /// @brief Stands an older file's screen against its parent, turned around their shared edge
        static PlacedScreen placeAgainst(const PlacedScreen& parent, const DeskAttachment& attachment, const Vector2& size);

        /// @brief How far an older file's screen is moved along the shared edge from where the parent starts, by its Align and Offset
        static f32 getShift(const PlacedScreen& parent, const DeskAttachment& attachment, const Vector2& size);

        static constexpr f32
            _guessedDotsPerInch { 96.0f }, //of a screen without a size, at a scaling factor of 1
            _sensorBarGap { 15.0f }; //mm between the main screen's edge and the sensor bar's centre
    };
}