#pragma once
#include "ColorPicker.hpp"
#include "ColorPreview.hpp"
#include "Environment.hpp"
#include "Histogram.hpp"
#include "Background.hpp"
#include "Border.hpp"
#include "IClickable.hpp"
#include "IPointerFilter.hpp"
#include "IWidget.hpp"
#include "IContainer.hpp"
#include "LineDiagram.hpp"
#include "MultilineTextBox.hpp"
#include "SeparatorLine.hpp"
#include "Signal.hpp"
#include "Vector3.hpp"
#include "Vector2.hpp"
#include <list>
#include <memory>
#if RETROFUTURAGUI_MEDIA
    #include "Video.hpp"
#endif

namespace RetroFuturaGUI
{
    template<typename T>
    concept ScrollViewWidgetTypes =
           std::same_as<T, Label>  || std::same_as<T, Button> || std::same_as<T, Lasagna> || std::same_as<T, TextBox>
        || std::same_as<T, Model> || std::same_as<T, Image> || std::same_as<T, SvgImage> || std::same_as<T, CheckBox> 
        || std::same_as<T, RadioButtonGroup> || std::same_as<T, Slider> || std::same_as<T, Knob> || std::same_as<T, ProgressBar> || std::same_as<T, Table>
        || std::same_as<T, Prefab> || std::same_as<T, Environment> || std::same_as<T, ScrollView>
        || std::same_as<T, SeparatorLine> || std::same_as<T, ColorPreview> || std::same_as<T, Video> || std::same_as<T, Histogram>
        || std::same_as<T, MultilineTextBox> || std::same_as<T, LineDiagram> || std::same_as<T, ColorPicker>;

    class ScrollView final : public IWidget, public IClickable, public IPointerFilter, public IContainer
    {
    public:
        enum class ScrollEnable : u32
        {
            AllDisabled = 0,
            X = 1,
            Y = 1 << 1,
            Z = 1 << 2
        };

        /// @brief Combines scroll axes, so EnableScrolling(ScrollEnable::X | ScrollEnable::Y) enables both.
        friend constexpr ScrollEnable operator |(const ScrollEnable left, const ScrollEnable right)
        {
            return static_cast<ScrollEnable>(static_cast<u32>(left) | static_cast<u32>(right));
        }

        enum class ScrollAxis : u32
        {
            X,
            Y,
            Z,
            Horizontal = X,
            Vertical = Y,
            Applicatal = Z
        };

        enum class HorizontalSpanAlignment : u32
        { 
            Center, Left, Right 
        };

        enum class VerticalSpanAlignment : u32
        { 
            Center, Top, Bottom 
        };

        enum class ApplicatalSpanAlignment : u32
        { 
            Center, Front, Back
        };

        struct CellSpanAlignment
        {
            HorizontalSpanAlignment _Horizontal { HorizontalSpanAlignment::Center };
            VerticalSpanAlignment _Vertical { VerticalSpanAlignment::Center };
            ApplicatalSpanAlignment _Applicatal { ApplicatalSpanAlignment::Center };
        };

        struct ScrollViewCell
        {
            Vector3
                _Position { 0.0f },
                _Size { 0.0f };
            std::unique_ptr<IWidget> _Widget { nullptr };
            bool _PendingRemoval { false };
        };

        ScrollView(std::string_view name, Projection* projection, IHierarchyNode* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow);
        ScrollView() = delete;
        ScrollView(const ScrollView&) = delete;
        ScrollView(ScrollView&&) = delete;
        ~ScrollView() = default;
        auto operator =(const ScrollView&) = delete;
        auto operator =(ScrollView&&) = delete;

        void Draw() override;
        void EnableBackground(const bool enable);

        /// @brief Returns whether the background is drawn
        bool IsBackgroundEnabled() const;
        void EnableBorder(const bool enable);

        /// @brief Returns whether the border is drawn
        bool IsBorderEnabled() const;
        void EnableScrolling(const ScrollEnable enableMask);

        /// @brief Returns the axes the view scrolls along
        ScrollEnable GetEnabledScrolling() const;
        f32 GetScrollPosition(const ScrollAxis axis) const;
        void SetScrollPosition(const ScrollAxis axis, const f32 scrollPosition);

        /// @brief Returns how far the content can scroll along the axis, in pixels. How far it reaches past the view, 0 when it
        ///        fits. SetScrollPosition clamps to it, so a scroll bar maps its 0 to 1 onto 0 to this
        f32 GetMaxScrollPosition(const ScrollAxis axis) const;

        /// @brief Connects a slot to be called when the content scrolled along X. Only an axis that actually moved emits
        /// @param async If true, the slot is invoked asynchronously
        void Connect_OnXScrolled(const typename Signal<>::Slot& slot, const bool async);

        /// @brief Disconnects a previously connected OnXScrolled slot
        void Disconnect_OnXScrolled(const typename Signal<>::Slot& slot);

        /// @brief Connects a slot to be called when the content scrolled along Y. Only an axis that actually moved emits
        /// @param async If true, the slot is invoked asynchronously
        void Connect_OnYScrolled(const typename Signal<>::Slot& slot, const bool async);

        /// @brief Disconnects a previously connected OnYScrolled slot
        void Disconnect_OnYScrolled(const typename Signal<>::Slot& slot);

        /// @brief Connects a slot to be called when the content scrolled along Z. Only an axis that actually moved emits
        /// @param async If true, the slot is invoked asynchronously
        void Connect_OnZScrolled(const typename Signal<>::Slot& slot, const bool async);

        /// @brief Disconnects a previously connected OnZScrolled slot
        void Disconnect_OnZScrolled(const typename Signal<>::Slot& slot);

        /// @brief Sets the axis the cells stack along, one after the other (Vertical by default). Along Z they stack away from the
        ///        eye, from the view's front face, and draw from the back. With Z scrolling on (EnableScrolling), the cells scrolled
        ///        past the front or lying beyond the view's depth are left out, and the frontmost cell under the pointer covers the ones behind it
        void SetAlignmentDirection(const ScrollAxis direction);

        /// @brief Returns the axis the cells stack along
        ScrollAxis GetAlignmentDirection() const;

        /// @brief Sets the room between one cell and the next along the stacking axis, in pixels (0 by default)
        void SetCellPadding(const f32 padding);

        /// @brief Returns the room between one cell and the next, in pixels
        f32 GetCellPadding() const;

        /// @brief Sets how far one line of the mouse wheel scrolls, in pixels (20 by default). A notch scrolls as many lines as the
        ///        system is set to (3 unless changed), or a whole view when it scrolls a page per notch. A view that scrolls along Z
        ///        but not Y takes the plain wheel for the depth. Away from the user goes deeper
        void SetWheelScrollStep(const f32 step);

        /// @brief Returns how far one line of the mouse wheel scrolls, in pixels
        f32 GetWheelScrollStep() const;

        /// @brief Decides what the widgets inside see of the mouse: A ScrollView may hide a press while it decides between click and scroll, or take the pointer away while scrolling
        ///        Outside its border the pointer is gone for them, since what lies there is cut away. In a stack along Z only the frontmost cell under the pointer sees it
        void FilterPointer(PointerState& pointer, const IHierarchyNode* reader) const override;

        /// @brief Constructs a widget of type T after the last cell and takes ownership of it.
        /// @param args Constructor arguments after the parent window, such as a Lasagna's AxisDefinition or an Image's path.
        /// @return The new widget, or nullptr when the name is already taken. The pointer stays valid until the widget is removed.
        /// @warning Call from the GUI thread only, never from an async slot: a widget creates OpenGL objects, and those must stay on the context's thread.
        template<ScrollViewWidgetTypes T, typename... Args>
        T* AddWidget(std::string_view name, Args&&... args)
        {
            if(findCell(name))
            {
                std::println("ERROR::SCROLLVIEW::WIDGET_NAME_TAKEN::{}::{}", _name, name);
                return nullptr;
            }

            std::unique_ptr<T> widget { std::make_unique<T>(name, &_projection, this, _widgetTypeID, _parentWindow, std::forward<Args>(args)...) };
            T* addedWidget { widget.get() };
            adoptWidget(std::move(widget));
            return addedWidget;
        }

        /// @brief Removes the widget with the given name, and the cells after it move up to close the gap.
        ///        The widget is destroyed at the start of the next Interact, so a widget's own slot may remove it.
        /// @return false when no widget has that name.
        /// @warning Call from the GUI thread only, for the same reason as AddWidget.
        bool RemoveWidget(std::string_view name);

        /// @brief Returns the widget with the given name, or nullptr when there is none or it isn't a T.
        template<ScrollViewWidgetTypes T> T* GetWidget(std::string_view name) const
        {
            const ScrollViewCell* cell { findCell(name) };

            if(!cell)
                return nullptr;

            return dynamic_cast<T*>(cell->_Widget.get());
        }
        
        /// @brief Returns the ScrollViews's background
        Background& GetBackground();
        
        /// @brief Returns the ScrollViews's background
        const Background& GetBackground() const;

        /// @brief Returns the ScrollViews's border
        Border& GetBorder();
        
        /// @brief Returns the ScrollViews's border
        const Border& GetBorder() const;

    protected:
        void applySize(const Vector3& size) override;

        void applyPosition(const Vector3& position) override;

    private:
        /// @brief What a press inside the view has turned out to be so far.
        enum class PressPhase : u32
        {
            None,
            Deciding,   // Held back from the widgets until it moves past the drag threshold or is released
            Scrolling,  // Moved past the threshold along an axis the view can scroll and drags its content and has taken the pointer away from the widgets
            Replaying,  // Released while deciding, so it was a click and the geometrically underlying widgets see the press for this one frame, the release in the next
            HandedOver  // Moved past the threshold along an axis the view can't scroll, or nothing to scroll: the widgets see the real press until it is released
        };

        // Windows starts a drag after 4 px (SM_CXDRAG), so 5 px takes a deliberate move without catching the jitter of a click.
        static constexpr f32 _dragThreshold { 5.0f };

        /// @brief Sweeps the removed cells, follows the view's own press, passes the input on to the widgets, then scrolls by the wheel.
        void interact() override;

        /// @brief The first widget inside it to select for a Carousel it is on
        IWidget* findSelectableChild() override;

        /// @brief Passes the frame's update on to every widget, hidden ones included.
        void update() override;

        /// @brief Follows the pointer for the view itself: hover, and the press that becomes a drag scroll or a click.
        void followPointer();

        /// @brief Advances the current press: decides between a scroll and a click, drags the content, and ends the press on release.
        void updatePress(const PointerState& pointer, const bool isMouseInside);

        /// @brief True when the axis is enabled and holds more content than fits, so a drag along it can scroll.
        bool canScrollAlong(const ScrollEnable axis) const;

        /// @brief Scrolls the least that shows the child's whole cell along the axes that scroll. Where the cell is larger than
        ///        the view (it shows the widget inside it) or the start of whichever is larger still
        void bringChildIntoView(const IWidget& child, const IWidget& widget) override;

        /// @brief Whether a cell in front of the child's covers the point in a stack along Z. As findPointerCell finds the pointer's
        bool isChildCoveredAt(const IWidget& child, const Vector2& windowPoint) const override;

        /// @brief Whether a cell lies within the view's depth. Neither scrolled past its front nor beyond its back. (Always true
        ///        while nothing scrolls along Z)
        bool isCellInDepth(const ScrollViewCell& cell) const;

        /// @brief Finds the frontmost cell under the pointer of a stack along Z (For FilterPointer, none in any other stack)
        void findPointerCell();

        /// @brief Whether the reading widget is the frontmost cell under the pointer or lies inside it
        bool isInsidePointerCell(const IHierarchyNode* reader) const;

        /// @brief Appends an already constructed widget. It isn't a template, so a future markup factory that builds widgets by type name can share it.
        void adoptWidget(std::unique_ptr<IWidget> widget);

        /// @brief Looks a cell up by its widget's name. Cells pending removal are skipped, so their names are free again at once.
        ScrollViewCell* findCell(std::string_view name);
        const ScrollViewCell* findCell(std::string_view name) const;
        void layoutCells();
        Vector3 getSpanAlignmentFactors() const;
        Vector3 contentToWindow(const Vector3& point) const;
        Vector3 getInnerSize() const;
        void applyColors(const ColorState state) override;

        /// @brief Moves the content by as much as the pointer moved since the last frame, on every enabled axis but Z.
        void dragScroll(const Vector2& mousePosition);

        /// @brief Scrolls by the frame's wheel, and along Z by its pinch, while the mouse is inside, and takes the parts it scrolled
        ///        by. Called after the widgets inside interacted, so a nested ScrollView takes them first.
        void scrollByWheel();

        /// @brief Emits OnRelease for the view's own press and resets its colors.
        void releasePress(const bool isMouseInside);

        /// @brief Scrolls to the given position, clamped to the content, and emits the signal of every axis that moved.
        void applyScrollPosition(const Vector3& scrollPosition);

        bool isScrollEnabled(const ScrollEnable axis) const;

        void performPendingRemoval();

        Background _background { &_projection };
        Border _border { &_projection, { ._OnWidthChange = [this]() { layoutCells(); }, ._OnCornerRadiiChange = {} } }; //the cells scroll through what the border leaves inside it
        ScrollEnable _enableMask { ScrollEnable::Y };
        ScrollAxis _alignmentDirection { ScrollAxis::Vertical };
        CellSpanAlignment _cellSpanAlignment {};
        Vector3
            _scrollPosition {},
            _contentExtent {};
        Vector2
            _previousMousePosition {},
            _pressPosition {};
        PressPhase _pressPhase { PressPhase::None };
        std::list<ScrollViewCell> _items {};
        const IWidget* _pointerCell { nullptr }; //the frontmost cell under the pointer in a stack along Z.Oonly compared and never dereferenced!
        f32
            _cellPadding { 0.0f },
            _wheelScrollStep { 20.0f }; //pixels per line of the wheel
        Signal<>
            _onXScrolled,
            _onXScrolledAsync,
            _onYScrolled,
            _onYScrolledAsync,
            _onZScrolled,
            _onZScrolledAsync;
        bool
            _showBackground { false },
            _showBorder { false },
            _hasPendingRemovals { false }; // RemoveWidget marked a cell, so the next Interact erases it
    };
}