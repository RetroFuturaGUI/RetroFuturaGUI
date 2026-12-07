#pragma once
#include "IncludeHelper.hpp"
#include "ColorMap.hpp"
#include "Displacement.hpp"
#include "Glow.hpp"
#include "I3dGraph.hpp"
#include "LineLabels.hpp"
#include "PointMarker.hpp"
#include "Pulse.hpp"
#include "Polyline3d.hpp"
#include "ValueGrid.hpp"
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace RetroFuturaGUI
{
    /// @brief Draws every bound set of points as a line through a GraphHolder's box, a marker on each point (scatter), or both
    class Line3dGraph final : public I3dGraph
    {
    public:
        /// @brief Constructs a Line3dGraph with non-owning data. Data must be updated externally, and must remain valid for the
        ///        lifetime of the graph or be replaced by an empty span
        Line3dGraph(std::string_view name, Projection* projection, IHierarchyNode* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow);
        Line3dGraph() = delete;
        Line3dGraph(const Line3dGraph&) = delete;
        Line3dGraph(Line3dGraph&&) = delete;
        ~Line3dGraph() override = default;
        auto operator =(const Line3dGraph&) = delete;
        auto operator =(Line3dGraph&&) = delete;

        void Draw() override;

        /// @brief Binds the points of line lineIndex, in the holder's axes' values. They aren't copied but read every frame, so
        ///        they may change in place. An empty span takes the line's data away
        void SetData(const uSize lineIndex, std::span<const glm::vec3> points);

        /// @brief Binds a grid of heights, in the Y axis' values, and draws each of its rows as a line: along the X axis over
        ///        SetGridRange, the rows spread along the Z axis, as a Surface3dGraph lays out the same grid. Each line is
        ///        colored by its heights through GetColorMap(). The values aren't copied but read every frame, so they may
        ///        change in place. It takes the place of the lines bound one by one until SetData(lineIndex, points) binds one
        void SetData(const ValueGrid& grid);

        /// @brief Sets the values a bound grid spans. On the X axis from its first column to its last, on the Z axis from
        ///        its first row to its last. -1 to 1 on both by default
        /// @bechaml name XRange
        /// @bechaml group XRange ZRange
        void SetGridRange(const glm::vec2& xRange, const glm::vec2& zRange);

        /// @brief Returns the values a bound grid spans on the X axis, from its first column to its last
        const glm::vec2& GetXRange() const;

        /// @brief Returns the values a bound grid spans on the Z axis, from its first row to its last
        const glm::vec2& GetZRange() const;

        /// @brief Fixes the heights the color map's first and last colors stand for, x and y. Without it they follow the bound
        ///        grid's lowest and highest height
        void SetColorRange(const glm::vec2& range);

        /// @brief Has the color map follow the bound grid's lowest and highest height again (default)
        void FollowDataColorRange();

        /// @brief Returns the heights the color map's first and last colors stand for now
        glm::vec2 GetColorRange() const;

        /// @brief Returns the colors a bound grid's lines take by height, from the lowest's to the highest's
        ColorMap& GetColorMap();

        /// @brief Returns the colors a bound grid's lines take by height
        const ColorMap& GetColorMap() const;

        /// @brief Returns what moves every line's points by bound values as they are laid out, such as an audio's bands.
        ///        Each point by the values at its place along its line, up or away from the box's middle axis
        Displacement& GetDisplacement();

        /// @brief Returns what moves every line's points by bound values
        const Displacement& GetDisplacement() const;

        /// @brief Returns what scales every line around the box's middle by a bound level, such as an audio's loudness
        Pulse& GetPulse();

        /// @brief Returns what scales every line by a bound level
        const Pulse& GetPulse() const;

        /// @brief Returns how many lines there are, bound or not
        uSize GetLineCount() const;

        /// @brief Sets what is drawn of every set: its line (LineGraphMask::Line, the default), a marker on each of its points
        ///        (LineGraphMask::Scatter, shaped by GetPointMarker()), or both. A set of a single point shows only as a marker
        void SetGraphMask(const LineGraphMask mask);

        /// @brief Returns what is drawn of every set
        LineGraphMask GetGraphMask() const;

        /// @brief Sets the color of line lineIndex, its markers and its label. It may be set before the line is bound.
        void SetLineColor(const uSize lineIndex, const glm::vec4 color);

        /// @brief Returns the color of line lineIndex, transparent for a line that doesn't exist yet
        glm::vec4 GetLineColor(const uSize lineIndex) const;

        /// @brief Sets the width of every line, in screen pixels, however far away it lies. The hovered line is drawn
        ///        _hoverThicknessIncrease wider
        void SetLineThickness(const f32 thickness);

        /// @brief Returns the width of every line, in screen pixels
        f32 GetLineThickness() const;

        /// @brief Sets where the lines' labels (SetLabel) show: beside every line's first point (LineLabelMask::Always, styled
        ///        by GetLineLabels()), the hovered line's next to the pointer (LineLabelMask::OnHover), both, or nowhere
        ///        (LineLabelMask::None, the default)
        void SetLineLabelMask(const LineLabelMask mask);

        /// @brief Returns where the lines' labels show.
        LineLabelMask GetLineLabelMask() const;

        /// @brief Shows the hovered point's values next to the pointer. "Label: (x, y, z)" together with LineLabelMask::OnHover
        void EnableHoverValue(const bool enable);

        /// @brief Returns whether the hovered point's values show next to the pointer
        bool IsHoverValueEnabled() const;

        /// @brief Returns the glow around the lines, hidden until GetLineGlow().Show(true). Each line's glow has its line's color
        ///        unless EnableGlowLineColor(false) gives them the glow's own first color. Flavors reach it as the graph's glow
        Glow& GetLineGlow();

        /// @brief Returns the glow around the lines
        const Glow& GetLineGlow() const;

        /// @brief Has each line's glow take its line's color (the default), or, with false, the glow's own colors
        void EnableGlowLineColor(const bool enable);

        /// @brief Returns whether each line's glow takes its line's color
        bool IsGlowLineColorEnabled() const;

        /// @brief Returns the mark drawn on every point while the graph mask holds LineGraphMask::Scatter, and on the hovered
        ///        point of a line without them: its shape, size and colors. It stays upright on the screen
        PointMarker& GetPointMarker();

        /// @brief Returns the mark drawn on every point
        const PointMarker& GetPointMarker() const;

        /// @brief Returns the labels beside the lines' first points (LineLabelMask::Always): their text, in each line's color unless
        ///        GetLineLabels().EnableLineColor(false) gives them the text's own colors
        LineLabels& GetLineLabels();

        /// @brief Returns the labels beside the lines' first points
        const LineLabels& GetLineLabels() const;

        /// @brief Returns the line and the point under the pointer, the point of that line nearest it on the screen
        /// @return false when the pointer is on no line, leaving both as they were
        bool GetHoveredPoint(uSize& outLine, uSize& outPoint) const;

        /// @brief Connects a slot called when the hovered line or its point under the pointer changes, hovering a line
        ///        included, with the line and the point
        void Connect_OnHoverChanged(const typename Signal<uSize, uSize>::Slot& slot, const bool async);
        void Disconnect_OnHoverChanged(const typename Signal<uSize, uSize>::Slot& slot);

        /// @brief Connects a slot called when the pointer leaves the lines
        void Connect_OnHoverEnded(const typename Signal<>::Slot& slot, const bool async);
        void Disconnect_OnHoverEnded(const typename Signal<>::Slot& slot);

        /// @brief Connects a slot called on a press on a line, with the line and the point nearest the press
        void Connect_OnPointClicked(const typename Signal<uSize, uSize>::Slot& slot, const bool async);
        void Disconnect_OnPointClicked(const typename Signal<uSize, uSize>::Slot& slot);

    private:
        void interact() override;

        /// @brief Creates lines until there are lineCount of them, with a label each.
        void growLinesTo(const uSize lineCount);

        /// @brief Places every line's points in the box from its data. The data isn't owned and may change in place, so this
        ///        runs every frame.
        void updatePoints();

        /// @brief Lays a bound grid's rows out as the lines' data, and finds its lowest and highest height
        void updateGrid();

        /// @brief The point of a line, in the axes' values, moved by the displacement and the pulse: alongLine from 0 at the
        ///        line's start to 1 at its end
        glm::vec3 movePoint(const glm::vec3& value, const f32 alongLine, const glm::vec3& middle, const f32 scale) const;

        void drawLines();
        void drawLine(const uSize lineIndex, const f32 thickness);

        /// @brief Draws the markers of every line, the hovered line's last and larger
        void drawMarkers();

        /// @brief Draws a marker on each of the line's points, growth pixels larger than set
        void drawLineMarkers(const uSize lineIndex, const f32 growth);

        void drawLineLabels();

        /// @brief Draws a marker on the hovered point where the lines have none, and the text next to it
        void drawHover();

        /// @brief Finds the line and the point under the pointer
        void followHover(const PointerState& pointer);

        /// @brief Tells the slots when the hovered line or point changed, or the hover ended
        void emitHoverChange(const bool wasHovered, const uSize previousLine, const uSize previousPoint);

        /// @brief Tells the slots of a press on a line
        void followPointClick(const PointerState& pointer);

        /// @brief How far a window point lies from what the graph mask draws of the line, its line or markers growth pixels
        ///        larger, and the line's point nearest it on the screen. Nothing when it lies on neither
        std::optional<f32> measureHover(const glm::vec2& windowPoint, const uSize lineIndex, const f32 growth, uSize& outPoint) const;

        /// @brief "Label: (x, y, z)", or whichever of the two is shown
        std::string composeHoverText() const;

        /// @brief The line's color, as a span of one for a text: the Polyline3d's own, so it outlives the text drawing with it
        std::span<const glm::vec4> getLineColors(const uSize lineIndex) const;

        /// @brief Has the glow take the graph part of the widget's flavors again when they changed since it last did
        void followGlowFlavors();

        static constexpr f32
            _hoverThicknessIncrease = 2.0f,
            _markerDepth = 0.5f; //how much nearer than its point a marker lies, so the line doesn't cut through it

        std::vector<std::span<const glm::vec3>> _data {};
        ValueGrid _grid {};
        std::vector<std::vector<glm::vec3>> _gridRows {};
        std::vector<f32> _lineHeights {};
        glm::vec2
            _xRange { -1.0f, 1.0f },
            _zRange { -1.0f, 1.0f },
            _gridRange { 0.0f }; //the bound grid's lowest and highest height
        std::optional<glm::vec2> _fixedColorRange {};
        ColorMap _colorMap {};
        Displacement _displacement {};
        Pulse _pulse {};
        std::vector<std::vector<glm::vec3>> _points {}; //the data in the box's layout
        std::vector<std::unique_ptr<Polyline3d>> _lines {};
        PointMarker _pointMarker { &_projection };
        LineLabels _lineLabels { &_projection };
        LineGraphMask _graphMask { LineGraphMask::Line };
        LineLabelMask _lineLabelMask { LineLabelMask::None };
        f32 _lineThickness { 3.0f };
        Glow _lineGlow {};
        std::vector<u32> _glowFlavorHashes {}; //the flavors the glow last took, to notice when the widget's change
        u32 _glowStyleGeneration { 0 };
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
            _isGridBound { false },
            _isGlowLineColorEnabled { true },
            _showHoverValue { false },
            _lineHovered { false },
            _wasPressed { false };
    };
}