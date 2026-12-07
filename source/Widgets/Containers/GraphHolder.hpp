#pragma once
#include "IncludeHelper.hpp"
#include "Background.hpp"
#include "DiagramAxis.hpp"
#include "Environment.hpp"
#include "IContainer.hpp"
#include "IWidget.hpp"
#include "I3dGraph.hpp"
#include "Polyline3d.hpp"
#include "Signal.hpp"
#include <array>
#include <chrono>
#include <concepts>
#include <memory>
#include <optional>
#include <print>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace RetroFuturaGUI
{
    /// @brief One of the three axes of a GraphHolder's box. X to the right, Y up and Z toward the viewer, before the box is turned
    enum class GraphAxis : u32
    {
        X,
        Y,
        Z
    };

    /// @brief A box inside an Environment that holds 3D graphs (I3dGraph) and other widgets such as Models
    class GraphHolder final : public IWidget, public IContainer
    {
    public:
        GraphHolder(std::string_view name, Projection* projection, IHierarchyNode* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow);
        GraphHolder() = delete;
        GraphHolder(const GraphHolder&) = delete;
        GraphHolder(GraphHolder&&) = delete;
        ~GraphHolder() override = default;
        auto operator =(const GraphHolder&) = delete;
        auto operator =(GraphHolder&&) = delete;

        /// @brief Builds a graph of type T in the holder and owns it. It draws its data in the holder's box, over or under the
        ///        graphs attached before it. Graphs draw in the order they were attached
        /// @param args Constructor arguments after the parent window
        /// @return The new graph, or nullptr, building nothing, when the name is taken. It lives until it is removed or the
        ///         holder is destroyed
        /// @warning Call from the GUI thread only. A graph creates OpenGL objects, and those must stay on the context's thread
        /// @bechaml items I3dGraph
        template<std::derived_from<I3dGraph> T, typename... Args>
        T* AddWidget(std::string_view name, Args&&... args)
        {
            return attachWidget<T>(name, EnvironmentPlacement {}, std::forward<Args>(args)...);
        }

        /// @brief Builds a widget of type T in the holder, such as a Model, and owns it. Its placement's position is in the axes'
        ///        values, so it sits at a point of the data, its size is a factor of the box's half size on each axis, zoomed
        ///        with the box, and its rotation in degrees turns it inside the box
        /// @return The new widget, or nullptr, building nothing, when the name is taken
        /// @warning Call from the GUI thread only
        template<std::derived_from<IWidget> T, typename... Args>
            requires (!std::derived_from<T, I3dGraph>)
        T* AddWidget(std::string_view name, const EnvironmentPlacement& placement, Args&&... args)
        {
            return attachWidget<T>(name, placement, std::forward<Args>(args)...);
        }

        /// @brief Removes the widget with the given name. It is destroyed at the start of the next Interact, so its own slot may remove it
        /// @return false when no widget has that name
        bool RemoveWidget(std::string_view name);

        /// @brief Returns the widget with the given name, or nullptr when there is none or it isn't a T
        template<std::derived_from<IWidget> T> T* GetWidget(std::string_view name) const
        {
            const EnvironmentEntry* entry { findEntry(name) };

            if(!entry)
                return nullptr;

            return dynamic_cast<T*>(entry->_Widget.get());
        }

        /// @brief Returns how many widgets the holder holds, graphs included
        uSize GetWidgetCount() const;

        /// @brief Moves a widget that isn't a graph within the box. A graph always draws its data where the axes put it
        /// @return false when no widget has that name
        bool SetPlacement(std::string_view name, const EnvironmentPlacement& placement);

        /// @brief Returns where the widget with the given name sits, or nullptr when there is none
        const EnvironmentPlacement* GetPlacement(std::string_view name) const;

        /// @brief Sets whether the widget with the given name is drawn. A hidden widget keeps its placement
        void ShowWidget(std::string_view name, const bool show);

        /// @brief Returns whether the widget with the given name is drawn. false when there is none
        bool IsWidgetShown(std::string_view name) const;

        /// @brief Sets the values the axis runs from and to, across the whole box. Every graph in the holder draws through them
        ///        -1 to 1 by default. With max below min the axis runs the other way. When zoomed, the box shows less or more of
        ///        them around their middle (SetZoom)
        void SetAxisRange(const GraphAxis axis, const f32 min, const f32 max, const bool emitSignal);

        /// @brief Returns the value at the axis' start, as SetAxisRange set it
        f32 GetAxisMin(const GraphAxis axis) const;

        /// @brief Returns the value at the axis' end, as SetAxisRange set it
        f32 GetAxisMax(const GraphAxis axis) const;

        /// @brief Returns the value at the start of the axis the box shows, zoomed
        f32 GetShownAxisMin(const GraphAxis axis) const;

        /// @brief Returns the value at the end of the axis the box shows, zoomed
        f32 GetShownAxisMax(const GraphAxis axis) const;

        /// @brief Sets how far the box zooms in along every axis, around the middle of their ranges. At 2 each axis shows half
        ///        its range, at 0.5 twice it. Kept within the zoom limits. 1 by default
        void SetZoom(const f32 zoom, const bool emitSignal);

        /// @brief Returns how far the box zooms in
        f32 GetZoom() const;

        /// @brief Sets the least and the most the box zooms in, by the wheel, a pinch or SetZoom. 0.1 and 100 by default
        /// @bechaml name MinimumZoom
        /// @bechaml group MinimumZoom MaximumZoom
        void SetZoomLimits(const f32 minimum, const f32 maximum);

        /// @brief Returns the least the box zooms in
        f32 GetMinimumZoom() const;

        /// @brief Returns the most the box zooms in
        f32 GetMaximumZoom() const;

        /// @brief Connects a slot that runs when the ranges the box shows change, by zooming or SetAxisRange
        void Connect_OnAxisRangesChanged(const typename Signal<>::Slot& slot, const bool async);

        /// @brief Disconnects a previously connected OnAxisRangesChanged slot
        void Disconnect_OnAxisRangesChanged(const typename Signal<>::Slot& slot);

        /// @brief Returns the box's x axis. Its title, the numbers along it, the lines across the back faces at every number and
        ///        its line along the box's edge. Hidden until GetXAxis().Show(true). Each axis is drawn along the edge of the box
        ///        that lies lowest on the screen, or leftmost for an axis that runs up the screen, and its numbers and title stay  upright
        DiagramAxis& GetXAxis();

        /// @brief Returns the box's x axis
        const DiagramAxis& GetXAxis() const;

        /// @brief Returns the box's y axis, as GetXAxis() the x axis
        DiagramAxis& GetYAxis();

        /// @brief Returns the box's y axis
        const DiagramAxis& GetYAxis() const;

        /// @brief Returns the box's z axis, as GetXAxis() the x axis
        DiagramAxis& GetZAxis();

        /// @brief Returns the box's z axis
        const DiagramAxis& GetZAxis() const;

        /// @brief Returns the back faces of the box, the three it shows from inside however it is turned: their colors, fill
        ///        and effects. Faint white by default
        Background& GetBoxFaces();

        /// @brief Returns the back faces of the box
        const Background& GetBoxFaces() const;

        /// @brief Shows or hides the back faces of the box. Shown by default. The lines across them show with their axes
        /// @bechaml setter
        /// @bechaml name BoxFacesShown
        void ShowBoxFaces(const bool show);

        /// @brief Returns whether the back faces of the box show
        bool AreBoxFacesShown() const;

        /// @brief Sets how the box is turned inside the holder, in degrees: x tilts it toward or away from the viewer, y turns it
        ///        around its own up axis. Over the holder's own rotation
        void SetViewRotation(const glm::vec2& degrees);

        /// @brief Returns how the box is turned inside the holder, in degrees
        glm::vec2 GetViewRotation() const;

        /// @brief Sets what the pointer can do with the box. Dragging it turns it (GraphInteractionMask::DragRotation): across the
        ///        screen around its up axis, up and down toward or away from the viewer. The wheel and a pinch over it zoom
        ///        along every axis, a double-click zooms back to the ranges SetAxisRange set (GraphInteractionMask::Zoom)
        ///        Nothing by default
        void SetInteractionMask(const GraphInteractionMask mask);

        /// @brief Returns what the pointer can do with the box
        GraphInteractionMask GetInteractionMask() const;

        /// @brief Draws the box's back faces and the lines across them, the widgets in attachment order cut to the box, then the axes
        void Draw() override;

    protected:
        /// @brief Sets half the box's size on each axis, in window pixels, and places the widgets anew
        void applySize(const glm::vec3& size) override;

        /// @brief Sets the window position of the box's center, moving the widgets along
        void applyPosition(const glm::vec3& position) override;

    private:
        friend class I3dGraph; //draws its data through valueToLayout, in the frame the box is turned in

        /// @brief A number along an axis: its value's place in the box, as a fraction of the axis, and its text
        struct AxisNumber
        {
            f32 _Fraction { 0.0f };
            std::string _Text {};
        };

        /// @brief Where an axis is drawn this frame. The edge of the box along it, in the box's layout, and the numbers along it
        struct AxisLayout
        {
            glm::vec3
                _Start { 0.0f },
                _End { 0.0f };
            glm::vec2 _Outward { 0.0f, -1.0f }; //on the screen, away from the box
            std::vector<AxisNumber> _Numbers {};
        };

        template<std::derived_from<IWidget> T, typename... Args>
        T* attachWidget(std::string_view name, const EnvironmentPlacement& placement, Args&&... args)
        {
            if(findEntry(name))
            {
                std::println("ERROR::GRAPH_HOLDER::WIDGET_NAME_TAKEN::{}::{}", _name, name);
                return nullptr;
            }

            std::unique_ptr<T> widget { std::make_unique<T>(name, &_projection, this, _widgetTypeID, _parentWindow, std::forward<Args>(args)...) };
            T* attachedWidget { widget.get() };
            _entries.push_back(EnvironmentEntry { ._Widget = std::move(widget), ._Placement = placement, ._Show = true });
            placeWidget(_entries.back());
            return attachedWidget;
        }

        /// @brief Sweeps the removed widgets, turns the box while it is dragged and zooms it, then passes the frame's input on
        ///        to the shown widgets in attachment order, in the frame the box is turned in
        void interact() override;

        /// @brief Places the widgets whose motions move them, then passes the frame's update on to every widget
        void update() override;

        EnvironmentEntry* findEntry(std::string_view name);
        const EnvironmentEntry* findEntry(std::string_view name) const;

        /// @brief A graph over the whole box; any other widget at its placement, from the axes' values
        void placeWidget(const EnvironmentEntry& entry) const;

        /// @brief The placement a widget shows now: its own with its motions on top
        static EnvironmentPlacement getShownPlacement(const EnvironmentEntry& entry);

        /// @brief A point of the data, in the axes' values, in the box's untilted layout
        glm::vec3 valueToLayout(const glm::vec3& value) const;

        /// @brief Where a value lies along the axis the box shows, from 0 at its start to 1 at its end
        f32 getAxisFraction(const glm::length_t axis, const f32 value) const;

        /// @brief The values the box shows along the axis: its set range, zoomed around its middle
        glm::vec2 getShownRange(const glm::length_t axis) const;

        /// @brief Whether a point of the box's untilted layout lies inside the box, where it isn't cut away
        bool isInsideBox(const glm::vec3& layoutPoint) const;

        /// @brief Places every widget anew, after the box or its ranges changed
        void placeWidgets() const;

        void emitAxisRangesChanged();

        /// @brief The axis along x (0), y (1) or z (2), for the loops over all three
        DiagramAxis& getAxis(const glm::length_t axis);
        
        const DiagramAxis& getAxis(const glm::length_t axis) const;

        /// @brief Turns the box around its center by the view rotation
        glm::mat4 getViewTurn() const;

        /// @brief Turns the box while the pointer drags it, once it moved past the drag threshold
        void followDrag(const PointerState& pointer, const bool isPressStart);

        /// @brief Zooms by the wheel and a pinch over the box, and back to the set ranges on a double-click
        void followZoom(const PointerState& pointer, const bool isPressStart);

        /// @brief Counts a press on the box toward a double-click, which zooms back to the set ranges
        void followDoubleClick(const glm::vec2& windowPosition);

        /// @brief Whether the pointer lies over the box on the screen: inside the outline of its corners there
        bool isOverBox(const glm::vec2& windowPoint) const;

    //Drawn in the frame the box is turned in
        /// @brief A point of the layout, through the frame around the draw, as the projection gets it
        static glm::vec3 toDrawn(const glm::vec3& layoutPoint);

        /// @brief A point as the projection gets it, on the window, in pixels from its bottom left. Nothing behind the eye
        std::optional<glm::vec2> toWindow(const glm::vec3& drawnPoint) const;

        /// @brief Whether the face of the box on the side of the axis (side -1 or 1) turns its back to the eye, so it is drawn
        bool isBackFace(const glm::length_t axis, const f32 side) const;

        void drawBoxFaces();
        void drawBoxFace(const glm::length_t axis, const f32 side);

        /// @brief Picks the edge each shown axis is drawn along, and the numbers along it
        void layOutAxes();

        /// @brief The edge of the box the axis is drawn along: the lowest on the screen, or the leftmost for an axis running up it
        void pickAxisEdge(const glm::length_t axis, AxisLayout& layout) const;

        /// @brief The numbers along the axis, as many as its length on the screen has room for
        void pickAxisNumbers(const glm::length_t axis, AxisLayout& layout);

        /// @brief The lines across the back faces at every number of the shown axes
        void drawRangeLines();
        void drawAxisLines();
        void drawAxisTexts();

        /// @brief Draws text upright on the screen, its center at a point as the projection gets it
        void drawUprightText(WidgetText& text, const std::string& string, const glm::vec3& drawnCenter);

        /// @brief Takes the room for a text upright on the screen, unless a text drawn before this frame lies there
        /// @return false when the room is taken, and the text isn't to be drawn
        bool takeTextBox(const glm::vec3& drawnCenter, const glm::vec2& halfSize);

        /// @brief The distance between two numbers: the axis' own step, or the smallest of 1, 2 or 5 times a power of ten whose
        ///        numbers keep apart over the axis' length on the screen, needed pixels each
        static f64 chooseStep(const f64 low, const f64 high, const f32 length, const f32 needed, const f64 ownStep);

        /// @brief How many decimals the numbers of a step need
        static u32 decimalsOf(const f64 step);

        /// @brief The first color a part shows, transparent when it has none
        static glm::vec4 firstColorOf(const IWidgetDecoration& part);

        static uSize indexOf(const GraphAxis axis);

        static constexpr f32
            _dragThreshold = 4.0f,  //pixels the pointer moves pressed before the box turns
            _turnPerPixel = 0.4f,   //degrees the box turns per pixel dragged
            _axisTextGap = 6.0f,    //between the box's edge and the numbers, and between the numbers and the title
            _rangeLineInset = 0.5f, //how far the lines across a face lie inside it, so they don't flicker against it
            _textCenterOffset = 0.15f, //a text's middle lies this many glyph sizes below where it is placed
            _zoomPerNotch = 1.1f,   //how far one notch of the wheel zooms
            _cutTolerance = 0.5f;   //pixels the cut lies outside the box, so data on a face isn't cut away by rounding
        static constexpr f64 _stepTolerance { 1e-9 };
        static constexpr uSize _maxRangeNumbers { 100 };

        std::vector<EnvironmentEntry> _entries {};
        std::vector<std::unique_ptr<IWidget>> _removedWidgets {}; //destroyed at the start of the next Interact

        std::array<glm::vec2, 3> _ranges { glm::vec2(-1.0f, 1.0f), glm::vec2(-1.0f, 1.0f), glm::vec2(-1.0f, 1.0f) };
        DiagramAxis
            _xAxis { &_projection },
            _yAxis { &_projection },
            _zAxis { &_projection };
        std::array<AxisLayout, 3> _axisLayouts {};
        std::vector<glm::vec4> _drawnTextBoxes {}; //the numbers drawn this frame, as min x, min y, max x, max y
        Background _boxFaces { &_projection };
        Polyline3d _boxLine { &_projection }; //draws the lines across the faces and the axis lines one after another
        bool _areBoxFacesShown { true };

        GraphInteractionMask _interactionMask { GraphInteractionMask::None };
        bool _wasPressed { false };

    //Turning
        glm::vec2 _viewRotation { 0.0f };
        glm::vec2
            _pressPosition { 0.0f },
            _lastDragPosition { 0.0f };
        bool
            _isPressedOnBox { false },
            _isTurning { false };

    //Zooming
        f32 _zoom { 1.0f };
        glm::vec2 _zoomLimits { 0.1f, 100.0f };
        std::chrono::steady_clock::time_point _lastClickTime {};
        glm::vec2 _lastClickPosition { 0.0f };
        bool _hasPendingDoubleClick { false }; //the last press on the box can be the first of a double-click
        Signal<>
            _onAxisRangesChanged,
            _onAxisRangesChangedAsync;
    };
}