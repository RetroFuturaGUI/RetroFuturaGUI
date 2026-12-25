/* Shared OpenGL includes and the common enums (fill type, widget type ID, sizing
    mode, color state) used across the rendering and widget headers.
*/
#pragma once
#include "GlApi.hpp"
#include "config.hpp"
#include "Matrix4.hpp"
#include "Matrix3.hpp"
#include "IntVector4.hpp"
#include "IntVector2.hpp"
#include "Vector4.hpp"
#include "Vector3.hpp"
#include "Vector2.hpp"
#include <concepts>

namespace RetroFuturaGUI
{
    class Surface; //what a Window draws into
    class Window;
    class Lasagna;
    class Label;
    class Button;
    class TextBox;
    class Model;
    class Image;
    class SvgImage;
    class CheckBox;
    class RadioButton;
    class RadioButtonGroup;
    class Slider;
    class Knob;
    class ProgressBar;
    class Table;
    class Prefab;
    class MenuBar;
    class ColorPreview;
    class Video;
    class Histogram;
    class MultilineTextBox;
    class LineDiagram;
    class Environment;
    class ScrollView;
    class ColorPicker;
    class WindowTab;
    class Tab;
    class GraphHolder;
    class Line3dGraph;
    class Surface3dGraph;
    class StringList;

    RFG_EXPORT enum class FillType: u32
    {
        Solid,
        LinearShift,
        RadialShift,
        ConicShift
    };

    /// @brief The shape of the ColorPicker's field of colors.
    RFG_EXPORT enum class ColorFieldShape : u32
    {
        Circle,
        Square
    };

    RFG_EXPORT template<typename T>
    concept WidgetTypes =
           std::same_as<T, Window> || std::same_as<T, Label>  || std::same_as<T, Button> 
        || std::same_as<T, Lasagna> || std::same_as<T, TextBox>
        || std::same_as<T, Model> || std::same_as<T, Image> || std::same_as<T, SvgImage> 
        || std::same_as<T, CheckBox> || std::same_as<T, RadioButton> || std::same_as<T, RadioButtonGroup>
        || std::same_as<T, Slider> || std::same_as<T, Knob> || std::same_as<T, ProgressBar> || std::same_as<T, Table>
        || std::same_as<T, Prefab> || std::same_as<T, ColorPicker> || std::same_as<T, Tab> || std::same_as<T, GraphHolder>;

    RFG_EXPORT enum class WidgetTypeID : i32
    {
        None,
        Window,
        Lasagna,
        Label,
        Button,
        TextBox,
        Model,
        Image,
        SvgImage,
        CheckBox,
        RadioButton,
        RadioButtonGroup,
        Slider,
        ProgressBar,
        Table,
        Prefab,
        ComboBox,
        ExtendedComboBox,
        SeparatorLine,
        MenuBar,
        ColorPreview,
        Video,
        Histogram,
        MultilineTextBox,
        LineDiagram,
        Environment,
        ScrollView,
        ColorPicker,
        WindowTab,
        Tab,
        EnvironmentView,
        Node,
        Carousel,
        Knob,
        GraphHolder,
        Line3dGraph,
        Surface3dGraph,
        StringList,
        Unknown = -1
    };   

    RFG_EXPORT enum class SizingMode : u32
    {
        FIXED,
        FILL,
        FILL_X,
        FILL_Y,
        FILL_Z,
        FILL_XY,
        FILL_XZ,
        FILL_YZ,
        FILL_XYZ
    };

    /// @brief Which colors a part shows. Color states follow the following hiearchy: Disabled, Invalid, Clicked, Hover,
    ///        Selected, Enabled. A part that has no colors for Invalid shows the state below it
    RFG_EXPORT enum class ColorState : u32
    {
        Enabled,
        Disabled,
        Clicked,
        Hover,
        Selected,
        Invalid
    };

    RFG_EXPORT inline constexpr uSize ColorStateCount { 6 };

    /// @brief What a line graph draws of its data, as a mask: SetGraphMask(LineGraphMask::Line | LineGraphMask::Scatter)
    RFG_EXPORT enum class LineGraphMask : u32
    {
        Line = 1,
        Scatter = 1 << 1
    };

    RFG_EXPORT constexpr LineGraphMask operator |(const LineGraphMask left, const LineGraphMask right)
    {
        return static_cast<LineGraphMask>(static_cast<u32>(left) | static_cast<u32>(right));
    }

    RFG_EXPORT constexpr bool HasLineGraphMode(const LineGraphMask mask, const LineGraphMask mode)
    {
        return 0 != (static_cast<u32>(mask) & static_cast<u32>(mode));
    }

    /// @brief Where a line graph shows its lines' labels (SetLabel), as a mask. SetLineLabelMask(LineLabelMask::Always | LineLabelMask::OnHover)
    RFG_EXPORT enum class LineLabelMask : u32
    {
        None = 0,
        Always = 1,      //at the start of every line, styled by GetLineLabels()
        OnHover = 1 << 1 //the hovered line's, in the text next to the pointer, styled by GetHoverText()
    };

    RFG_EXPORT constexpr LineLabelMask operator |(const LineLabelMask left, const LineLabelMask right)
    {
        return static_cast<LineLabelMask>(static_cast<u32>(left) | static_cast<u32>(right));
    }

    RFG_EXPORT constexpr bool HasLineLabelMode(const LineLabelMask mask, const LineLabelMask mode)
    {
        return 0 != (static_cast<u32>(mask) & static_cast<u32>(mode));
    }

    /// @brief What the pointer can do with a GraphHolder's box, as a mask. SetInteractionMask(GraphInteractionMask::DragRotation | GraphInteractionMask::Zoom)
    RFG_EXPORT enum class GraphInteractionMask : u32
    {
        None = 0,
        DragRotation = 1, //dragging the box turns it
        Zoom = 1 << 1     //the wheel and a pinch over the box zoom along every axis, a double-click zooms back to the set ranges
    };

    RFG_EXPORT constexpr GraphInteractionMask operator |(const GraphInteractionMask left, const GraphInteractionMask right)
    {
        return static_cast<GraphInteractionMask>(static_cast<u32>(left) | static_cast<u32>(right));
    }

    RFG_EXPORT constexpr bool HasGraphInteraction(const GraphInteractionMask mask, const GraphInteractionMask interaction)
    {
        return 0 != (static_cast<u32>(mask) & static_cast<u32>(interaction));
    }

    /// @brief Returns the mask with interaction added, or taken out when isOn is false
    RFG_EXPORT constexpr GraphInteractionMask WithGraphInteraction(const GraphInteractionMask mask, const GraphInteractionMask interaction, const bool isOn)
    {
        return static_cast<GraphInteractionMask>(isOn ? static_cast<u32>(mask) | static_cast<u32>(interaction) : static_cast<u32>(mask) & ~static_cast<u32>(interaction));
    }

    /// @brief What a Model draws of its meshes, as a mask: SetDrawMask(ModelDrawMask::Color | ModelDrawMask::Wireframe)
    RFG_EXPORT enum class ModelDrawMask : u32
    {
        Texture = 1,       //the mesh's texture, or its material's color where it has none
        Color = 1 << 1,    //the color SetColor gives, gray by default; with Texture it tints the texture
        Wireframe = 1 << 2 //the lines along the mesh's polygons, as GetWireframe().Show(true)
    };

    RFG_EXPORT constexpr ModelDrawMask operator |(const ModelDrawMask left, const ModelDrawMask right)
    {
        return static_cast<ModelDrawMask>(static_cast<u32>(left) | static_cast<u32>(right));
    }

    RFG_EXPORT constexpr bool HasModelDrawMode(const ModelDrawMask mask, const ModelDrawMask mode)
    {
        return 0 != (static_cast<u32>(mask) & static_cast<u32>(mode));
    }

    /// @brief Returns the mask with mode added, or taken out when isOn is false
    RFG_EXPORT constexpr ModelDrawMask WithModelDrawMode(const ModelDrawMask mask, const ModelDrawMask mode, const bool isOn)
    {
        return static_cast<ModelDrawMask>(isOn ? static_cast<u32>(mask) | static_cast<u32>(mode) : static_cast<u32>(mask) & ~static_cast<u32>(mode));
    }

    /// @brief The axes something moves or scales along, as a mask: Axis::X | Axis::Y
    RFG_EXPORT enum class Axis : u32
    {
        X = 1,
        Y = 1 << 1
    };

    RFG_EXPORT constexpr Axis operator |(const Axis left, const Axis right)
    {
        return static_cast<Axis>(static_cast<u32>(left) | static_cast<u32>(right));
    }

    RFG_EXPORT constexpr bool HasAxis(const Axis mask, const Axis axis)
    {
        return 0 != (static_cast<u32>(mask) & static_cast<u32>(axis));
    }

    /// @brief What a text's glyphs jitter by (GlyphJitter), as a mask: JitterModes::Move | JitterModes::Rotate
    RFG_EXPORT enum class JitterModes : u32
    {
        None = 0,
        Move = 1,
        Scale = 1 << 1,
        Rotate = 1 << 2 //around Z, in the text's plane
    };

    RFG_EXPORT constexpr JitterModes operator |(const JitterModes left, const JitterModes right)
    {
        return static_cast<JitterModes>(static_cast<u32>(left) | static_cast<u32>(right));
    }

    RFG_EXPORT constexpr bool HasJitterMode(const JitterModes mask, const JitterModes mode)
    {
        return 0 != (static_cast<u32>(mask) & static_cast<u32>(mode));
    }

    /// @brief Returns the mask with mode added, or taken out when isOn is false
    RFG_EXPORT constexpr JitterModes WithJitterMode(const JitterModes mask, const JitterModes mode, const bool isOn)
    {
        return static_cast<JitterModes>(isOn ? static_cast<u32>(mask) | static_cast<u32>(mode) : static_cast<u32>(mask) & ~static_cast<u32>(mode));
    }
}