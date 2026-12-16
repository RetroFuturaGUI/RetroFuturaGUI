#pragma once
#include "IncludeHelper.hpp"
#include "DeskLayout.hpp"
#include "DeskPlacement.hpp"
#include "DialogKit.hpp"
#include "Popup.hpp"
#include "ScreenBadge.hpp"
#include <glm/glm.hpp>
#include <array>
#include <chrono>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace RetroFuturaGUI
{
    class Button;
    class CheckBox;
    class ComboBox;
    class Environment;
    class EnvironmentView;
    class FishtankVR;
    class Label;
    class Model;
    class TextBox;

    /// @brief Fishtank VR's screen settings! A virtual representation of the user's desk. A 3D preview on the left shows each connected screen as
    ///        a dark box (housing) with the room seen through its picture from the preview's camera (and the sensor bar, if present). Going
    ///        around the desk by dragging the preview is moving the head. Laid out right, the room reads as one behind all frames.
    ///        The panel on the right holds the selected screen's fields and the tracker's
    class FishtankSettings final : public Popup<DeskLayout>, protected DialogKit
    {
    public:
        /// @param desk The desk to start from, as the settings file holds it. Every connected screen is given the place it
        ///        stands at now (DeskPlacement::PinScreens), mainScreen at the origin
        FishtankSettings(FishtankVR& fishtankVR, const DeskLayout& desk, const Screen& mainScreen);
        FishtankSettings() = delete;
        FishtankSettings(const FishtankSettings&) = delete;
        FishtankSettings(FishtankSettings&&) = delete;
        auto operator =(const FishtankSettings&) = delete;
        auto operator =(FishtankSettings&&) = delete;
        ~FishtankSettings() override = default;

    private:
        /// @brief The number fields, each a text box. The first ones belong to the selected screen, the others to the tracker
        enum class NumberField : u32
        {
            DiagonalSize,
            AspectRatio,
            FrameLeft,
            FrameRight,
            FrameTop,
            FrameBottom,
            Depth,
            PositionX,
            PositionY,
            PositionZ,
            Angle,
            Tilt,
            SensorBarWidth,
            SensorBarX,
            SensorBarY,
            SensorBarZ,
            SensorBarAngle,
            SensorBarTilt,
            EyeOffsetX,
            EyeOffsetY,
            EyeOffsetZ,
            Count
        };

        /// @brief A connected screen in the preview
        struct ScreenPiece
        {
            std::string _Name {};
            Model* _Box { nullptr };
            EnvironmentView* _Picture { nullptr };
            Label* _Number { nullptr };
        };

        /// @brief What a drag in the preview does, picked by what it began on and the keys held when it moved past the drag threshold
        enum class Grab : u32
        {
            View, //goes around the desk: on the empty space, or the main screen, which doesn't move
            Move, //moves a box or the bar across the desk
            Lift, //Shift: moves it up and down
            Turn, //Ctrl: turns it around the vertical
            Tilt //Ctrl + Shift: leans it back
        };

        /// @brief The line from the preview's camera through the pointer, in desk space
        struct PointerRay
        {
            glm::vec3
                _Origin { 0.0f },
                _Direction { 0.0f, 0.0f, -1.0f };
        };

        /// @brief Builds the bar, the preview and the panel in the window, the window as tall as the panel's rows
        void build(const std::string& mainName);

        /// @brief Builds the panel's fields, a row each, their labels in the first column of the panel
        void attachPanel(Lasagna& lasagna, const AxisDefinition& axis, const glm::vec2& windowSize);

        /// @brief Builds a label in the panel's first column of the row
        void attachLabel(Lasagna& lasagna, const uSize row, std::string_view text, const AxisDefinition& axis, const glm::vec2& windowSize);

        /// @brief Builds a number field over count columns of the row, column value columns past the panel's first one
        void attachNumber(Lasagna& lasagna, const NumberField field, const uSize row, const uSize column, const uSize count, const AxisDefinition& axis, const glm::vec2& windowSize);

        /// @brief Builds the preview: a box and a picture for each connected screen, the sensor bar and its LEDs
        void attachPreview(Lasagna& lasagna);

        /// @brief Makes the screen at the index the one the panel shows, the combo box and the preview following
        void selectScreen(const uSize index);

        /// @brief Shows the selected screen's values in its fields
        void showScreenFields();

        /// @brief Shows the tracker's values in its fields
        void showTrackerFields();

        /// @brief Each frame. Reads the fields into the desk, marks the invalid ones and lets OK confirm only while none is,
        ///        places the screens anew when the desk changed, and follows the pointer over the preview
        void followFields();

        /// @brief Follows a drag in the preview, by what it grabbed, and comes closer or goes farther by the wheel over it
        void followPointer();

        /// @brief Picks what the drag does, once it moved past the drag threshold: what the press began on, the keys held
        void startGrab();

        /// @brief Moves, lifts, turns or tilts the grabbed box or bar to where the pointer is now, snapped unless Alt is held
        void followGrab(const glm::vec2& point);

        /// @brief Shows each screen's number on it and on its box, for a few seconds
        void identify();

        /// @brief Takes every box back to where the system's display layout puts it
        void arrangeAsTheSystem();

        /// @brief Places the screens anew after the desk changed, remembers it as shown and has the real screens show it too
        void placeDesk();

        /// @brief Each frame. Shows the dots the tracking Wii Remote's camera sees, the eye read from them, and the eye in the preview
        void showTracking();

        /// @brief Returns the line from the preview's camera through a point of the window, in desk space. Nothing while the
        ///        preview has no size
        std::optional<PointerRay> getPointerRay(const glm::vec2& windowPoint) const;

        /// @brief Returns the box's middle moved, within the snap distance, so a face lies flush against a neighbour's face that
        ///        is parallel to it, or level with a neighbour's. Along the directions the drag moves it in only
        glm::vec3 snapBox(const std::string& name, const glm::vec3& middle, const bool isLifting) const;

        /// @brief Returns the sensor bar's centre moved onto the top or bottom edge of a box, centred on it, within the snap distance.
        ///        Moved across the desk, only its distance across counts, and it takes the edge's height
        glm::vec3 snapSensorBar(const glm::vec3& centre, const bool isLifting) const;

        /// @brief Returns the angle in degrees on a neighbour's, or square to it or turned round from it, within a few degrees,
        ///        else in steps. The screen of that name isn't a neighbour of itself
        f32 snapAngle(const f32 angle, std::string_view name) const;

        /// @brief Returns the angle in degrees on the nearest step
        static f32 snapStep(const f32 angle);

        /// @brief Returns how far the preview's camera stands from the desk's middle (in mm)
        f32 getEyeDistance() const;

        /// @brief Places the boxes, pictures and sensor bar in the preview as the desk and the view have them, when either
        ///        changed, and has each picture show the room from the preview's camera
        void showPreview();

        /// @brief Aims the view at the desk's middle from where a viewer facing the sensor bar would be, far enough to see all of it
        void resetView();

        /// @brief Returns the field's number, or nothing when its text isn't a number it can hold
        std::optional<f32> readNumber(const NumberField field) const;

        /// @brief Shows a number in a field
        void showNumber(const NumberField field, const f32 value);

        /// @brief Returns the selected screen in the desk, or nullptr when the desk doesn't name it
        DeskScreen* findSelectedScreen();

        /// @brief Returns whether the selected screen is the main one, which doesn't move
        bool isMainSelected() const;

        /// @brief Returns the turn from desk space into the preview's units, by the view's yaw and pitch
        glm::mat3 getViewTurn() const;

        /// @brief Returns a point of the desk in the preview's units, in mm from its middle
        glm::vec3 toPreview(const glm::vec3& deskPoint) const;

        /// @brief Returns how a widget turned along the axes is placed: its rotation in degrees, Z * Y * X as IWidget composes it
        static glm::vec3 getRotation(const glm::mat3& axes);

        /// @brief Returns how a screen's box stands as the system turns its picture
        static std::string_view getOrientationText(const ScreenOrientation orientation);

        /// @brief Returns a number as a field shows it: as short as it reads back the same
        static std::string formatNumber(const f32 value);

        FishtankVR* _fishtankVR { nullptr };
        std::unique_ptr<ViewHost> _host { nullptr };
        DeskLayout _desk {};
        std::vector<PlacedScreen> _placed {}; //the main screen first
        std::string _mainName {};
        std::vector<ScreenPiece> _pieces {}; //the main screen first, as the screen combo box lists them
        uSize _selected { 0 };
        bool _isSensorBarSelected { false };

        //Widgets, owned by the scene's Lasagna and the preview.
        std::array<TextBox*, static_cast<uSize>(NumberField::Count)> _fields {};
        ComboBox
            * _screenChoice { nullptr },
            * _rotationChoice { nullptr },
            * _sourceChoice { nullptr },
            * _wiiRemoteChoice { nullptr };
        Environment* _cameraView { nullptr }; //the dots the Wii Remote's camera sees, flat in its 4:3 view
        std::array<Model*, 4> _dots {};
        Label
            * _eyeReadout { nullptr },
            * _cameraReadout { nullptr };
        Model* _eyeMarker { nullptr };
        std::string
            _shownEyeText {},
            _shownCameraText {};
        CheckBox* _showsRoom { nullptr };
        Label* _screenInfo { nullptr };
        Environment* _preview { nullptr };
        Model
            * _sensorBar { nullptr },
            * _leftLed { nullptr },
            * _rightLed { nullptr };
        Button
            * _ok { nullptr },
            * _cancel { nullptr },
            * _close { nullptr },
            * _resetView { nullptr },
            * _identify { nullptr },
            * _arrange { nullptr };
        std::vector<std::unique_ptr<ScreenBadge>> _badges {}; //while Identify shows the numbers
        std::chrono::steady_clock::time_point _identifyStart {};

        //The view of the preview.
        glm::vec3 _target { 0.0f }; //mm in desk space. The middle of the desk, which the view turns around
        f32
            _radius { 500.0f }, //mm from the middle to the farthest corner of the desk
            _yaw { 0.0f }, //degrees the view has gone around the desk to the left
            _pitch { 25.0f }, //degrees the view looks down onto the desk
            _zoom { 1.0f };
        glm::vec3 _shownExtent { 0.0f };
        bool _isPreviewChanged { true };

        //The pointer over the preview.
        glm::vec2
            _pressPoint { 0.0f },
            _lastPoint { 0.0f };
        bool
            _wasPressed { false },
            _isPressInPreview { false },
            _isDragging { false }, //moved past the drag threshold
            _isSensorBarClicked { false }, //by the press going on, as the bar's OnClick tells
            _isSensorBarGrabbed { false };
        std::optional<uSize>
            _clickedScreen {}, //the box the press going on began on, as its OnClick tells
            _grabbedScreen {};
        Grab _grab { Grab::View };
        glm::vec3
            _grabStart { 0.0f }, //where the grabbed box's middle or the bar's centre was when the drag began
            _grabPoint { 0.0f }, //where the pointer met the plane it moves along
            _grabPlaneNormal { 0.0f, 1.0f, 0.0f };
        f32
            _grabStartAngle { 0.0f },
            _grabStartTilt { 0.0f };

        std::string _shownDesk {}; //the desk as it was last placed, written out, to tell when a field changed it

        static constexpr uSize
            _panelRowCount { 21 },
            _previewColumnCount { 4 }, //under the preview, its buttons
            _labelColumn { _previewColumnCount },
            _firstValueColumn { _labelColumn + 1 },
            _columnCount { _firstValueColumn + 4 },
            _buttonRow { _panelRowCount + 1 };
        static constexpr f32
            _width { 1240.0f },
            _previewWidth { 760.0f },
            _labelWidth { 150.0f },
            _snapDistance { 10.0f }, //mm a face, an edge or the bar snaps from
            _snapAngle { 3.0f }, //degrees a turn snaps onto a neighbour's from
            _angleStep { 5.0f },
            _turnPerPixelDragged { 0.5f }, //degrees a box turns per pixel dragged across
            _tiltPerPixelDragged { 0.25f }, //degrees it leans per pixel dragged up
            _identifySeconds { 3.0f },
            _eyeMarkerSide { 30.0f }, //mm
            _dotSize { 0.04f }, //of a dot whose size the camera doesn't report, in the camera view's units
            _dotGrowth { 0.08f }, //added for a dot of the largest size
            _cameraViewHeight { 0.75f }, //half the camera view's height. The camera sees 4:3
            _barHeight { 40.0f },
            _rowHeight { 36.0f },
            _buttonRowHeight { 56.0f },
            _turnPerPixel { 0.4f }, //degrees the view turns per pixel dragged
            _zoomPerNotch { 1.15f },
            _viewMargin { 1.4f }, //the preview's half height at the first zoom, in the desk's radii. Room for what perspective draws larger near the camera
            _minimumZoom { 0.3f },
            _maximumZoom { 6.0f },
            _farthestPitch { 85.0f },
            _eyeDistance { 3.0f }, //the camera's distance from the desk's middle, in the preview's half heights
            _pictureLift { 0.6f }, //mm the picture lies in front of the box's face, so the two don't fight over depth
            _sensorBarOverhang { 20.0f }, //mm the sensor bar reaches past each LED group's centre
            _sensorBarThickness { 20.0f },
            _ledSide { 8.0f };
        inline static const glm::vec4
            _boxColor { 0.13f, 0.13f, 0.15f, 1.0f },
            _edgeColor { 0.42f, 0.42f, 0.48f, 1.0f },
            _selectedEdgeColor { 0.35f, 0.65f, 1.0f, 1.0f },
            _sensorBarColor { 0.06f, 0.06f, 0.07f, 1.0f },
            _ledColor { 0.85f, 0.15f, 0.35f, 1.0f },
            _eyeColor { 1.0f, 0.82f, 0.29f, 1.0f };
        inline static const std::array<glm::vec4, 4> _dotColors //as the controller test's Wii Remote page shows them
        {
            glm::vec4(0.1f, 1.0f, 1.0f, 1.0f),
            glm::vec4(1.0f, 0.42f, 0.62f, 1.0f),
            glm::vec4(1.0f, 0.82f, 0.29f, 1.0f),
            glm::vec4(0.49f, 1.0f, 0.42f, 1.0f)
        };
    };
}