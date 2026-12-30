#pragma once
#include "IncludeHelper.hpp"
#include "Environment.hpp"
#include "IContainer.hpp"
#include "IWidget.hpp"
#include "Signal.hpp"
#include "Transition.hpp"
#include <concepts>
#include <memory>
#include <print>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace RetroFuturaGUI
{
    /// @brief Lines widgets up on a ring inside an Environment and turns the ring one place at a time, so another widget comes to
    ///        the front. Every widget turns toward the eye wherever it is on the ring. A widget that animates itself goes into a
    ///        Node on the ring. The Node faces the eye, while the widget inside it keeps its own motions
    class Carousel final : public IWidget, public IContainer
    {
    public:
        /// @brief The axis the ring turns around
        enum class Axis : u32
        {
            X, // the ring stands upright
            Y, // the ring lies flat (default)
            Z  // the ring faces the eye
        };

        Carousel(std::string_view name, Projection* projection, IHierarchyNode* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow);
        Carousel() = delete;
        Carousel(const Carousel&) = delete;
        Carousel(Carousel&&) = delete;
        ~Carousel() override = default;
        auto operator =(const Carousel&) = delete;
        auto operator =(Carousel&&) = delete;

        /// @brief Builds a widget of type T on the next place of the ring and owns it. The Carousel passes its Environment's
        ///        projection and its window on to it
        /// @param placement Size and Position are in the Carousel's height on every axis, so a model keeps its proportions on a
        ///        wide ring. Position moves the widget off its place on the ring. Rotation turns it on top of facing the eye
        /// @return The new widget, or nullptr, building nothing, when the name is taken
        /// @warning Call from the GUI thread only: a widget creates OpenGL objects, and those must stay on the context's thread
        template<std::derived_from<IWidget> T, typename... Args>
        T* AddWidget(std::string_view name, const EnvironmentPlacement& placement, Args&&... args)
        {
            if(findEntry(name))
            {
                std::println("ERROR::CAROUSEL::WIDGET_NAME_TAKEN::{}::{}", _name, name);
                return nullptr;
            }

            std::unique_ptr<T> widget { std::make_unique<T>(name, &_projection, this, _widgetTypeID, _parentWindow, std::forward<Args>(args)...) };
            T* attachedWidget { widget.get() };
            _entries.push_back(EnvironmentEntry { ._Widget = std::move(widget), ._Placement = placement, ._Show = true });
            placeWidgets();
            return attachedWidget;
        }

        /// @brief Removes the widget with the given name. The others close up on the ring
        bool RemoveWidget(std::string_view name);

        /// @brief Returns the widget with the given name, or nullptr when there is none or it isn't a T
        template<std::derived_from<IWidget> T> T* GetWidget(std::string_view name) const
        {
            const EnvironmentEntry* entry { findEntry(name) };

            if(!entry)
                return nullptr;

            return dynamic_cast<T*>(entry->_Widget.get());
        }

        /// @brief Returns the widget with the given name, or nullptr when there is none
        IWidget* GetWidget(std::string_view name) const;

        /// @brief Returns the widget on the given place of the ring, or nullptr past the last one
        IWidget* GetWidget(const uSize index) const;

        /// @brief Returns how many widgets are on the ring
        uSize GetWidgetCount() const;

        /// @brief Changes the placement of the widget with the given name
        /// @return false when no widget has that name
        bool SetPlacement(std::string_view name, const EnvironmentPlacement& placement);

        /// @brief Returns the placement of the widget with the given name, or nullptr when there is none
        const EnvironmentPlacement* GetPlacement(std::string_view name) const;

        /// @brief Sets whether the widget with the given name is drawn. A hidden widget keeps its place, which stays empty
        void ShowWidget(std::string_view name, const bool show);

        /// @brief Returns whether the widget with the given name is drawn. false when there is none
        bool IsWidgetShown(std::string_view name) const;

        /// @brief Sets the axis the ring turns around
        void SetAxis(const Axis axis);

        /// @brief Returns the axis the ring turns around
        Axis GetAxis() const;

        /// @brief Turns the widget on the given place to the front, the shorter way round
        void SetFrontIndex(const uSize index, const bool emitSignal);

        /// @brief Returns the place of the widget at the front, or the one the ring is turning to
        uSize GetFrontIndex() const;

        /// @brief Sets how long a turn by one place takes and how it eases. 0 ms turns at once
        void SetTurnTransition(const Transition& transition);

        /// @brief Returns how long a turn by one place takes and how it eases
        const Transition& GetTurnTransition() const;

        /// @brief Turns the next widget to the front
        /// @bechaml slot
        void Next(const bool emitSignal);

        /// @brief Turns the previous widget to the front
        /// @bechaml slot
        void Previous(const bool emitSignal);

        /// @brief Connects a slot that runs when another widget is turned to the front
        void Connect_OnFrontChanged(const typename Signal<>::Slot& slot, const bool async);

        /// @brief Disconnects a previously connected OnFrontChanged slot
        void Disconnect_OnFrontChanged(const typename Signal<>::Slot& slot);

        /// @brief Draws the shown widgets from the back of the ring to its front
        void Draw() override;

    protected:
        /// @brief Sets the Carousel's size in window pixels: the ring's width, height and depth. The ring runs along the two
        ///        that aren't its axis. The height is the widgets' unit too. Places the widgets anew
        void applySize(const Vector3& size) override;

        /// @brief Sets the window position of the ring's center, moving the widgets along
        void applyPosition(const Vector3& position) override;

    private:
        /// @brief Sweeps the removed widgets, then passes the frame's input on to the shown widgets on the ring's near half, and
        ///        to the selected one while the ring still brings it there
        void interact() override;

        /// @brief Turns the ring, faces the widgets toward the eye, then passes the frame's update on to every widget
        void update() override;

        EnvironmentEntry* findEntry(std::string_view name);
        const EnvironmentEntry* findEntry(std::string_view name) const;

        /// @brief Places every widget on its place of the ring as the ring is turned now, facing the eye, and sorts the draw order
        void placeWidgets();

        /// @brief Where the given place of the ring is with the ring turned by the given places, from the Carousel's center in
        ///        window pixels, and how far toward the front it is (-1 at the back ... 1 at the front)
        std::pair<Vector3, f32> getRingOffset(const uSize index, const f32 turn) const;

        /// @brief The rotation, in degrees, that turns a widget at the given position toward the eye, with its own on top
        Vector3 getFacingRotation(const Vector3& position, const Vector3& ownRotation) const;

        /// @brief How far the given point is from the eye, larger further back
        f32 getEyeDistance(const Vector3& position) const;

        /// @brief Turns the ring so the widget the given number of places on comes to the front
        void turnBy(const i32 places, const bool emitSignal);

        /// @brief Turns the child to the front, the shorter way round, and emits OnFrontChanged
        void bringChildIntoView(const IWidget& child, const IWidget& widget) override;

        /// @brief Turns the ring on to the next widget that can be selected: with Left and Right, or Up and Down around the X axis.
        ///        The other two directions leave the ring
        IWidget* stepSelectionInside(const IWidget& selected, const SelectionDirection direction) override;

        /// @brief The place of the widget that is the given one or holds it. The widget count when none does
        uSize findPlaceOf(const IWidget& widget) const;

        /// @brief The placement a widget shows now. Its own with its motions on top
        static EnvironmentPlacement getShownPlacement(const EnvironmentEntry& entry);

        std::vector<EnvironmentEntry> _entries {};
        std::vector<std::unique_ptr<IWidget>> _removedWidgets {}; //destroyed at the start of the next Interact
        std::vector<uSize> _drawOrder {}; //back to front
        std::vector<bool> _nearHalf {}; //per place: whether it takes input
        Axis _axis { Axis::Y };
        TransitionValue<f32> _turn {}; //in places, unwrapped so a turn always goes the short way
        Transition _turnTransition { ._Duration = std::chrono::milliseconds(400), ._Easing = Easing::EaseInOut };
        Signal<>
            _onFrontChanged,
            _onFrontChangedAsync;
    };
}