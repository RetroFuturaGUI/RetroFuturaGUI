#pragma once
#include "IncludeHelper.hpp"
#include "IWidget.hpp"
#include "IContainer.hpp"
#include <glm/gtc/quaternion.hpp>
#include <concepts>
#include <memory>
#include <print>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include "Frame.hpp"

namespace RetroFuturaGUI
{
    class EnvironmentView;

    /// @brief How an Environment is scaled into the rectangle (Window/Scene) it is given
    enum class EnvironmentFit : u32
    {
        Contain,    // The whole Environment stays visible. In a rect of a different aspect ratio the remaining areas won't be covered by the Environment
        Cover,      // The box fills the whole rectangle. Overhangs are cut off when clipping is enabled
        KeepHeight, // The box's height fills the rectangle. A wider rectangle shows more on the sides, a narrower one less
        KeepWidth   // The box's width fills the rectangle. A taller rectangle shows more above and below, a shorter one less
    };

    /// @brief Where a widget sits inside an Environment in environment units (-1.0f ... 1.0f)
    struct EnvironmentPlacement
    {
        glm::vec3
            _Position { 0.0f },
            _Size { 1.0f },     // For a Model this is the scale applied to its mesh, so a mesh modelled within -1 ... 1 fills a box of the default extent.
            _Rotation { 0.0f }; // Degrees, applied in the same Z * Y * X order as IWidget::SetRotation, before the Environment's own rotation.
    };

    struct EnvironmentEntry
    {
        std::unique_ptr<IWidget> _Widget { nullptr };
        EnvironmentPlacement _Placement {};
        bool _Show { true };
    };

    /// @brief An empty room in which models and widgets are placed freely in its own environment units (-1.0f ... 1.0f)
    ///        Moving, resizing or rotating the Environment moves, resizes and rotates everything inside it alike.
    class Environment final : public IWidget, public IContainer
    {
    public:
        /// @brief Constructs an empty Environment that covers the whole projection until a parent places it
        Environment(std::string_view name, Projection* projection, IHierarchyNode* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow);
        Environment() = delete;
        Environment(const Environment&) = delete;
        Environment(Environment&&) = delete;
        ~Environment() override = default;
        auto operator =(const Environment&) = delete;
        auto operator =(Environment&&) = delete;

        /// @brief Builds a widget of type T in the Environment and owns it. The Environment is its parent, and passes its own
        ///        projection (SetPerspective) and its window on to it. Widgets draw in the order they were attached
        /// @param args Constructor arguments after the parent window, such as an Image's path.
        /// @return The new widget, or nullptr, building nothing, when the name is taken. The widget lives until it is removed
        ///         or the Environment is destroyed.
        /// @warning Call from the GUI thread only: a widget creates OpenGL objects, and those must stay on the context's thread.
        template<std::derived_from<IWidget> T, typename... Args>
        T* AddWidget(std::string_view name, const EnvironmentPlacement& placement, Args&&... args)
        {
            if(findEntry(name))
            {
                std::println("ERROR::ENVIRONMENT::WIDGET_NAME_TAKEN::{}::{}", _name, name);
                return nullptr;
            }

            std::unique_ptr<T> widget { std::make_unique<T>(name, &_viewProjection, this, _widgetTypeID, _parentWindow, std::forward<Args>(args)...) };
            T* attachedWidget { widget.get() };
            _entries.push_back(EnvironmentEntry { ._Widget = std::move(widget), ._Placement = placement, ._Show = true });
            placeWidget(_entries.back());
            return attachedWidget;
        }

        /// @brief Removes the widget with the given name. It is destroyed at the start of the next Interact, so its own slot may
        ///        remove it.
        /// @return false when no widget has that name.
        bool RemoveWidget(std::string_view name);

        /// @brief Returns the widget with the given name, or nullptr when there is none or it isn't a T.
        template<std::derived_from<IWidget> T> T* GetWidget(std::string_view name) const
        {
            const EnvironmentEntry* entry { findEntry(name) };

            if(!entry)
                return nullptr;

            return dynamic_cast<T*>(entry->_Widget.get());
        }

        /// @brief Moves the widget with the given name within the Environment.
        /// @return false when no widget has that name.
        bool SetPlacement(std::string_view name, const EnvironmentPlacement& placement);

        /// @brief Returns where the widget with the given name sits, or nullptr when there is none.
        const EnvironmentPlacement* GetPlacement(std::string_view name) const;

        /// @brief Sets whether the widget with the given name is drawn. A hidden widget keeps its placement.
        void ShowWidget(std::string_view name, const bool show);

        /// @brief Returns whether the widget with the given name is drawn. false when there is none.
        bool IsWidgetShown(std::string_view name) const;

        /// @brief Sets half the box's size on each axis, in environment units, and refits everything inside.
        /// @return false when any component is not positive, in which case nothing is changed.
        bool SetExtent(const glm::vec3& extent);

        /// @brief Returns half the box's size on each axis, in environment units.
        const glm::vec3& GetExtent() const;

        /// @brief Sets how the box is scaled into the Environment's rectangle, and refits everything inside.
        void SetFit(const EnvironmentFit fit);

        /// @brief Returns how the box is scaled into the Environment's rectangle.
        EnvironmentFit GetFit() const;

        /// @brief Returns how many window pixels one environment unit currently spans.
        f32 GetScale() const;

        /// @brief Converts a point from environment units to window coordinates, through the Environment's position, rotation and scale.
        glm::vec3 ToWindow(const glm::vec3& point) const;

        /// @brief Sets whether drawing is cut off at the Environment's rectangle. Off by default. Cover, KeepHeight and KeepWidth
        ///        need it to keep overhanging content off neighbouring widgets
        /// @note  The clip turns with a rotated Environment and under perspective it cuts what reaches past the rectangle on the
        ///        screen in front or behind of it  as well
        /// @bechaml setter
        /// @bechaml name Clipping
        void EnableClipping(const bool enable);

        /// @brief Returns whether drawing is cut off at the Environment's rectangle
        bool IsClippingEnabled() const;

        /// @brief Shows the Environment in a perspective of its own. Whatever its window shows, the eye viewingDistance pixels in
        ///        front of the Environment's center. So what ever lies further back in the room shrinks toward it
        ///        With it, the Environment clears the depth buffer before and after drawing its widgets, so models reaching behind
        ///        its plane aren't hidden by the layers behind it, and models reaching in front of it don't hide the layers in
        ///        front. Widgets drawn before it in the same layer lose their depth too
        void SetPerspective(const f32 viewingDistance);

        /// @brief Returns how far the eye sits in front of the Environment's center, in pixels. The viewing distance SetPerspective
        ///        set, 0 while the Environment is flat (SetOrthographic) or follows its window's projection
        f32 GetPerspective() const;

        /// @brief Moves the eye away from where SetPerspective puts it, in pixels: x right, y up, z toward the viewer. The room is
        ///        then seen through the Environment's rectangle as through a window from there, so what lies further back moves
        ///        further. The room's far end moves along, so coming closer doesn't cut it off. Fishtank VR sets it from where
        ///        the viewer's head is. Only shows while the Environment has a perspective of its own
        /// @bechaml internal
        void SetEyeOffset(const glm::vec3& offset);

        /// @brief Returns how far the eye is moved away from where SetPerspective puts it (in pixels)
        const glm::vec3& GetEyeOffset() const;

        /// @brief Keeps the room level while its window leans back by degrees, around the window's level line at axisHeight (pixels
        ///        from its bottom). Everything inside turns the other way around that line, so the room is seen as through a
        ///        leaning window. What cuts around the Environment stays where the window is. Fishtank VR sets it from the main
        ///        screen's Tilt. 0 by default
        /// @bechaml internal
        void SetWindowTilt(const f32 degrees, const f32 axisHeight);

        /// @brief Returns how many degrees the room's window leans back, which the room turns against
        f32 GetWindowTilt() const;

        /// @brief Shows the Environment flat, whatever its window shows: what lies further back keeps its size, and parallel edges
        ///        stay parallel. As with SetPerspective, the Environment clears the depth buffer before and after its widgets
        void SetOrthographic();

        /// @brief Returns whether the Environment is shown flat by SetOrthographic. false while it follows its window's projection,
        ///        even a flat one
        bool IsOrthographic() const;

        /// @brief Shows the Environment as its window does again (default)
        void FollowWindowProjection();

        /// @brief Sets whether the box's outline is drawn over the contents, which shows where the fit put it.
        void ShowDebugBox(const bool show);

        /// @brief Returns whether the box's outline is drawn over the contents
        bool IsDebugBoxShown() const;

        /// @brief Draws every shown widget in attachment order.
        void Draw() override;

    protected:
        /// @brief Sets the size of the Environment's rectangle, in window pixels, and refits everything inside.
        void applySize(const glm::vec3& size) override;

        /// @brief Sets the window position of the box's center, moving everything inside along.
        void applyPosition(const glm::vec3& position) override;

        /// @brief Sets the rotation of the box, in degrees, turning everything inside around the box's center.
        void applyRotation(const glm::vec3& rotation) override;

    private:
        friend class EnvironmentView; //draws the widgets through its camera, and passes them the pointer over it

        /// @brief Sweeps the removed widgets, then passes the frame's input on to the shown ones in attachment order. Through the
        ///        view the pointer is over, if any, else in this window
        void interact() override;

        /// @brief Passes the frame's input on to the shown widgets in attachment order
        void interactWidgets();

        /// @brief From this window's pixels back to the environment's own units, which a view's camera looks at
        glm::mat4 getUnitsFromLayout() const;

        /// @brief Draws every shown widget in attachment order
        void drawWidgets();

        /// @brief Draws the widgets once more through a camera looking at them in environment units, for an EnvironmentView, with
        ///        their open lists over them.
        void drawThrough(const glm::mat4& camera);

        /// @brief Passes the widgets the frame's input through a camera looking at them in environment units, for an
        ///        EnvironmentView the pointer is over
        void interactThrough(const glm::mat4& camera);

        /// @brief Passes the frame's update on to every widget, hidden ones included.
        void update() override;

        EnvironmentEntry* findEntry(std::string_view name);
        const EnvironmentEntry* findEntry(std::string_view name) const;

        /// @brief Recomputes the scale and orientation from the Environment's size, rotation, extent and fit, then places every widget anew.
        void applyTransform();
        void placeWidget(const EnvironmentEntry& entry) const;

        /// @brief The placement a widget shows now. Its own, on the widget it follows if any, turned toward what it looks at,
        ///        with its motions on top. depth stops a ring of widgets following or looking at each other
        EnvironmentPlacement getShownPlacement(const EnvironmentEntry& entry, const uSize depth = 0) const;

        /// @brief The direction from where the widget shows, in units, toward what it looks at, in the Environment's frame. Zero
        ///        while there is nothing to look at
        glm::vec3 getLookDirection(const EnvironmentEntry& entry, const glm::vec3& position, const uSize depth) const;
        void drawDebugBox();

        /// @brief Brings the projection the widgets inside draw through up-to-date. the window's, or the Environment's own at the
        ///        window's resolution. Flat, or in perspective vanishing at its center
        void followProjection();

        /// @brief Puts the eye of the Environment's own perspective in front of its center, moved by the eye offset
        void applyPerspective();

        /// @brief The frame its widgets draw and take the pointer in, which turns the level room into the leaning window. The
        ///        identity without a window tilt
        glm::mat4 getWindowTiltFrame() const;

        static constexpr f32 _farDistanceFactor { 10.0f }; //how far the room reaches past the eye, in viewing distances

        Projection _viewProjection; //declared before the widgets which point at it (so it outlives them)
        bool _hasOwnProjection { false }; //a perspective or a flat projection of its own, whatever its window shows
        f32 _viewingDistance { 1000.0f }; //pixels from the eye at rest to the Environment's center.
        glm::vec3 _eyeOffset { 0.0f }; //pixels from the eye at rest.
        f32
            _windowTilt { 0.0f }, //degrees the window leans back
            _windowTiltHeight { 0.0f }; //pixels from the window's bottom to the line it leans back around
        std::vector<EnvironmentEntry> _entries {};
        std::vector<std::unique_ptr<IWidget>> _removedWidgets {}; //destroyed at the start of the next Interact
        std::vector<EnvironmentView*> _views {}; //showing this Environment, each adding and removing itself
        EnvironmentView* _heldView { nullptr }; //the view a press held now began on, which keeps the input until it is let go
        glm::vec3 _extent { 1.0f };
        EnvironmentFit _fit { EnvironmentFit::Contain };
        f32 _scale { 1.0f };
        glm::quat _orientation { glm::vec3(0.0f) };
        std::unique_ptr<Frame> _debugBox { nullptr };
        std::vector<glm::vec4> _debugBoxColor { glm::vec4(0.35f, 0.9f, 1.0f, 1.0f) };
        bool
            _clippingOn { false },
            _drawDebugBox { false },
            _isPressHeldInWindow { false };
    };
}