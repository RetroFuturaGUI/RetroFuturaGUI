#pragma once
#include "HoverText.hpp"
#include "Glow.hpp"
#include "IncludeHelper.hpp"
#include "config.hpp"
#include "IRangedMultiValue.hpp"
#include "LineLabels.hpp"
#include "PointMarker.hpp"
#include "Text.hpp"
#include <memory>
#include <string>
#include <string_view>
#include <vector>
#include "Polyline.hpp"

namespace RetroFuturaGUI
{
    /// @brief How a LineDiagram lays lines of different lengths along its track
    enum class LineSpacing : u32
    {
        ByIndex,
        Stretched
    };

    /// @brief Draws every bound set as a line
    class LineDiagram final : public IRangedMultiValue
    {
    public:
        /// @brief Constructs a LineDiagram widget with non-owning data. Data must be updated externally, and must remain valid for the lifetime of the LineDiagram or be set to nullptr.
        LineDiagram(std::string_view name, Projection* projection, IHierarchyNode* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow);
        LineDiagram() = delete;
        LineDiagram(const LineDiagram&) = delete;
        LineDiagram(LineDiagram&&) = delete;
        ~LineDiagram() = default;
        auto operator =(const LineDiagram&) = delete;
        auto operator =(LineDiagram&&) = delete;

        void Draw() override;

        /// @brief Sets what is drawn of every set: its line (LineGraphMask::Line, the default), a marker on each of its points
        ///        (LineGraphMask::Scatter, shaped by GetPointMarker()), or both (LineGraphMask::Line | LineGraphMask::Scatter).
        ///        A set of a single value shows only as a marker
        void SetGraphMask(const LineGraphMask mask);

        /// @brief Returns what is drawn of every set
        LineGraphMask GetGraphMask() const;

        /// @brief Sets the label of the line drawn for set index - shown at the start of the line (LineLabelMask::Always) and next to the pointer while it is hovered (LineLabelMask::OnHover).
        void SetLabel(const uSize index, std::string_view labelText);

        /// @brief Returns the label of the line drawn for set index, empty for a line that doesn't exist yet
        std::string_view GetLabel(const uSize index) const;

        /// @brief Sets the color of the line drawn for set lineIndex, and of its label. It may be set before the set is bound.
        void SetLineColor(const uSize lineIndex, const glm::vec4 color);

        /// @brief Returns the color of the line drawn for set lineIndex, transparent for a line that doesn't exist yet
        glm::vec4 GetLineColor(const uSize lineIndex) const;

        /// @brief Sets the width of every line, in pixels. The line under the cursor is drawn _hoverThicknessIncrease wider.
        void SetLineThickness(const f32 thickness);

        /// @brief Returns the width of every line, in pixels
        f32 GetLineThickness() const;

        /// @brief Sets the font of the line labels and of the text next to the pointer. Text draws nothing until it has a font.
        void SetLabelFontFamily(std::string_view fontFamily, const f32 fontSize, const FontSizeUnit sizeUnit, const PlatformBridge::Fonts::Slant slant, const PlatformBridge::Fonts::Weight fontWeight);

        /// @brief Returns the label font family, empty until set
        const std::string& GetLabelFontFamily() const;

        /// @brief Returns the label font slant
        PlatformBridge::Fonts::Slant GetLabelFontSlant() const;

        /// @brief Returns the label font weight
        PlatformBridge::Fonts::Weight GetLabelFontWeight() const;

        /// @brief Returns the label font size in the given unit.
        f32 GetLabelFontSize(const FontSizeUnit sizeUnit) const;

        /// @brief Sets where the lines' labels (SetLabel) show: at the start of every line (LineLabelMask::Always, styled by
        ///        GetLineLabels(); labels of lines that start close together overlap), the hovered line's next to the pointer
        ///        (LineLabelMask::OnHover), both, or nowhere (LineLabelMask::None, the default)
        void SetLineLabelMask(const LineLabelMask mask);

        /// @brief Returns where the lines' labels show.
        LineLabelMask GetLineLabelMask() const;

        /// @brief Shows the value at the pointer next to it - "Label: value" together with LineLabelMask::OnHover. Hexadecimal while ShowHexNumbers is on.
        void EnableHoverValue(const bool enable);

        /// @brief Returns whether the value at the pointer shows next to it
        bool IsHoverValueEnabled() const;

        /// @brief Returns the glow around the lines, drawn under them and hidden until GetLineGlow().Show(true): full at a line's
        ///        edge and fading out over its width. Each line's glow has its line's color unless EnableGlowLineColor(false) gives
        ///        them the glow's own; a line shows a glow's first color, without gradients. Flavors reach it as the graph's glow
        Glow& GetLineGlow();

        /// @brief Returns the glow around the lines
        const Glow& GetLineGlow() const;

        /// @brief Has each line's glow take its line's color (the default), or, with false, the glow's own colors
        void EnableGlowLineColor(const bool enable);

        /// @brief Returns whether each line's glow takes its line's color rather than the glow's own
        bool IsGlowLineColorEnabled() const;

        /// @brief Returns the line and the data point under the pointer, the point nearest it along the line
        /// @return false when the pointer is on no line, leaving both as they were
        bool GetHoveredPoint(uSize& outLine, uSize& outPoint) const;

        /// @brief Connects a slot called when the hovered line or its data point under the pointer changes, hovering a line
        ///        included, with the line and the point
        void Connect_OnHoverChanged(const typename Signal<uSize, uSize>::Slot& slot, const bool async);
        void Disconnect_OnHoverChanged(const typename Signal<uSize, uSize>::Slot& slot);

        /// @brief Connects a slot called when the pointer leaves the lines
        void Connect_OnHoverEnded(const typename Signal<>::Slot& slot, const bool async);
        void Disconnect_OnHoverEnded(const typename Signal<>::Slot& slot);

        /// @brief Connects a slot called on a press on a line, with the line and the data point nearest the press
        void Connect_OnPointClicked(const typename Signal<uSize, uSize>::Slot& slot, const bool async);
        void Disconnect_OnPointClicked(const typename Signal<uSize, uSize>::Slot& slot);

        /// @brief Returns the text next to the pointer and the box behind it. The text has its line's color by default, so without
        ///        the box it would vanish where it crosses its own line
        /// @brief Sets how lines of different lengths are laid along the track: spaced by the longest set (ByIndex, the default),
        ///        where a shorter line ends early or holds its last value (EnableClampToLastValue), or each stretched across the whole
        ///        track (Stretched), for sets that cover the same span at different resolutions, such as 32 and 64 frequency bands
        void SetLineSpacing(const LineSpacing spacing);

        /// @brief Returns how lines of different lengths are laid along the track
        LineSpacing GetLineSpacing() const;

        HoverText& GetHoverText();

        /// @brief Returns the text next to the pointer and the box behind it
        const HoverText& GetHoverText() const;

        /// @brief Returns the mark drawn on every data point: its shape, size and colors. Drawn while the graph mask holds
        ///        LineGraphMask::Scatter (SetGraphMask). A point a shorter line only holds its last value at gets none
        PointMarker& GetPointMarker();

        /// @brief Returns the mark drawn on every data point
        const PointMarker& GetPointMarker() const;

        /// @brief Returns the labels at the start of the lines (LineLabelMask::Always). Their text, in each line's color unless
        ///        GetLineLabels().EnableLineColor(false) gives them the text's own colors
        LineLabels& GetLineLabels();

        /// @brief Returns the labels at the start of the lines
        const LineLabels& GetLineLabels() const;

    private:
        /// @brief Fits the plot between the axes, then the lines into it
        void alignElementsToTrack() override;

        /// @brief Half the widest line on every side, so no line reaches past the axes or the border
        glm::vec2 getPlotInset() const override;

        /// @brief A point of a line, from -0.5 to 0.5 across the data area, in the plot's frame
        glm::vec2 toPlotPoint(const glm::vec2& point) const;

        /// @brief Draws a marker on every line's data points, the hovered line's last and larger, as its line
        void drawPointMarkers();

        /// @brief Draws a marker on the line's data points, growth pixels larger than set
        void drawLineMarkers(const uSize lineIndex, const Background& track, const f32 growth);
        void drawGraph() override;
        void interact() override;

        /// @brief Finds the line and the point under the pointer
        void followHover(const PointerState& pointer);

        /// @brief Tells the slots when the hovered line or point changed, or the hover ended
        void emitHoverChange(const bool wasHovered, const uSize previousLine, const uSize previousPoint);

        /// @brief Tells the slots of a press on a line.
        void followPointClick(const PointerState& pointer);

        /// @brief Creates lines, each with its own points, until there are lineCount of them.
        void growLinesTo(const uSize lineCount);

        /// @brief Places the line over the track, inside its border.
        void alignLine(const uSize lineIndex, const Background& track);

        /// @brief Rebuilds every line's points from its set. The data isn't owned and may change in place, so this runs every frame.
        void updatePoints();

        /// @brief Rebuilds the points of set lineIndex, spaced by the longest set or stretched across the track (SetLineSpacing)
        void updateLinePoints(const uSize lineIndex);

        void drawLine(const uSize lineIndex, const f32 thickness);

        /// @brief Has the glow take the graph part of the widget's flavors again when they changed since it last did
        void followGlowFlavors();

        /// @brief Whether point, in window pixels, lies on what the graph mask draws of the line: the line or its markers,
        ///        growth pixels wider than set
        bool isPointOnGraph(const glm::vec2& point, const uSize lineIndex, const f32 growth) const;

        /// @brief Whether point, in window pixels, lies on the line drawn thickness wide - within half of that of its center.
        bool isPointOnLine(const glm::vec2& point, const uSize lineIndex, const f32 thickness) const;

        /// @brief Whether point, in window pixels, lies within one of the line's markers, growth pixels larger than set
        bool isPointOnMarker(const glm::vec2& point, const uSize lineIndex, const f32 growth) const;

        /// @brief Finds the line under point, in window pixels - the topmost, as later lines are drawn over earlier ones.
        /// @return false when there is none, in which case lineIndex is left as it was.
        bool findHoveredLine(const glm::vec2& point, uSize& lineIndex) const;

        /// @brief The index of the line's data point nearest point, in window pixels: the nearest by x, in the line's own spacing
        uSize nearestPointIndex(const glm::vec2& point, const uSize lineIndex) const;

        void drawLineLabels();
        void drawLineLabel(const uSize lineIndex, const Background& track);

        /// @brief Draws the pointer on the hovered line's data point nearest the cursor, and the text next to it.
        void drawHoverPointer();
        void drawHoverMarker(const glm::vec2& pointerPosition, const Background& track);
        void drawHoverText(const glm::vec2& pointerPosition, const Background& track);

        /// @brief "Label: value", or whichever of the two is shown.
        std::string composeHoverText() const;
        std::string getLineLabelText(const uSize lineIndex) const;
        /// @brief The line's color, as a span of one for a text: the Polyline's own, so it outlives the text drawing with it.
        std::span<const glm::vec4> getLineColors(const uSize lineIndex) const;

        /// @brief Gives text the label font and lays its content out again in it. Nothing until SetLabelFontFamily.
        void applyLabelFont(Text* text) const;

        /// @brief Text clips its glyphs to a box around its position - for a label floating over the plot, a box that just holds it.
        static void fitClipBox(Text& text);

        /// @brief Window pixels into the track's own frame, in pixels: its position and screen-plane rotation undone, as isPointInsideRect does.
        static glm::vec2 toTrackSpace(const glm::vec2& point, const Background& track);

        /// @brief A point in the track's frame back into the world, zOffset above the track.
        static glm::vec3 toWorldSpace(const glm::vec2& trackPoint, const Background& track, const f32 zOffset);

        /// @brief How far an upright box of the given half size reaches along the track's own axes. The labels and the hover
        ///        text stay upright however the track turns, so on a vertical one their width runs across it
        static glm::vec2 getUprightExtents(const glm::vec2& halfSize, const Background& track);

        static constexpr const f32
            _hoverThicknessIncrease = 2.0f,
            _labelGap = 4.0f,
            _hoverTextPadding = 3.0f;
        f32
            _lineThickness { 4.0f };
        LineSpacing _lineSpacing { LineSpacing::ByIndex };
        LineGraphMask _graphMask { LineGraphMask::Line };
        Glow _lineGlow {};
        std::vector<u32> _glowFlavorHashes {}; //the flavors the glow last took, to notice when the widget's change
        u32 _glowStyleGeneration { 0 };
        bool _isGlowLineColorEnabled { true };
        std::vector<std::string> _labels {};
        std::vector<std::unique_ptr<Polyline>> _lines {};
        std::vector<std::vector<glm::vec2>> _points {};
        PointMarker _pointMarker { &_projection };
        uSize
            _hoveredLineIndex { 0 },
            _hoveredPointIndex { 0 };
        Signal<uSize, uSize>
            _onHoverChanged,
            _onHoverChangedAsync,
            _onPointClicked,
            _onPointClickedAsync;
        Signal<>
            _onHoverEnded,
            _onHoverEndedAsync;
        bool
            _lineHovered { false },
            _wasPressed { false };

    // Labels
        HoverText _hoverText { &_projection };
        LineLabels _lineLabels { &_projection };
        LineLabelMask _lineLabelMask { LineLabelMask::None };
        std::string _labelFontFamily {};
        f32 _labelFontSize { FontManager::ToPixels(16.0f, FontSizeUnit::Points) };
        PlatformBridge::Fonts::Slant _labelFontSlant { PlatformBridge::Fonts::Slant::Roman };
        PlatformBridge::Fonts::Weight _labelFontWeight { PlatformBridge::Fonts::Weight::Normal };
        bool _showHoverValue { false };
    };
}