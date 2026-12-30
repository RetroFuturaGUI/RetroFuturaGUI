#pragma once
#include "IncludeHelper.hpp"
#include <memory>
#include <optional>
#include <utility>
#include "Projection.hpp"
#include "Vector3.hpp"
#include "Vector4.hpp"
#include "Matrix4.hpp"
#include <span>
#include <string>
#include <string_view>
#include "Signal.hpp"
#include "IHierarchyNode.hpp"
#include "IPointerFilter.hpp"
#include "CursorIcon.hpp"
#include "Transition.hpp"
#include "Motion.hpp"
#include "StylingManager.hpp"
#include "Selection.hpp"
#include <initializer_list>

namespace RetroFuturaGUI
{
    class Tooltip; //not included: its text pulls in windows.h, whose min/max macros would reach every widget
    class ContextMenu;
    class FillStyle;
    class Background;
    class Border;
    class IWidgetDecoration;
    class WidgetText;
    class IStyledPart;
    class Scene;
    template<typename> class WidgetReference;

    //An interface with properties that all Widgets must implement.
    class IWidget : public IHierarchyNode
    {
        friend class Tooltip;
        friend class ContextMenu;
        friend class ScrollView; //finds the frontmost cell under the pointer with its widgets' own hit tests
        template<typename> friend class WidgetReference;
        friend class WidgetRegistry; //keeps the path hash up to date
        friend class DynamicLibWidgetManager; //styles a in DYNLIB_MODE
        friend class Window; //offers the selected widget the directions and Back before it moves the selection

    public:
        /// @brief Constructs a widget with the given name, under the given parent widget/window.
        IWidget(std::string_view name, Projection* projection, IHierarchyNode* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow);
        IWidget() = delete;
        virtual ~IWidget();

        /// @brief Reacts to all user input (Mouse, keyboard, gamepad, ...). Must be called before Update(). Inside 
        //         the same frame it draws in, so the pointer meets it where it is drawn!
        void Interact();

        /// @brief Does the per-frame work apart from input and drawing, such as a video advancing. Must be called after
        ///        Interact() and before Draw(). Runs for hidden widgets and windows too.
        void Update();

        /// @brief Draws the widget. Must be called after Update()!
        virtual void Draw() = 0;

        /// @brief Draws the widget at its opacity, which multiplies the opacity of whatever draws it. It also skips it while it is fully transparent. Containers draw their widgets with it. It 
        // draws tilted by its rotation around its center, inside the frame of whatever draws it (Shader::FrameScope)
        void DrawAtOpacity();

        /// @brief Sets how opaque the widget and everything inside it draw, 0 to 1, fading there over the widget's Opacity
        ///        transition (SetTransition). A fully transparent widget still takes the input. Hide it to stop that
        void SetOpacity(const f32 opacity);

        /// @brief Returns how opaque the widget draws now, midway while a fade runs
        f32 GetOpacity() const;

        /// @brief Connects a slot to be called when the widget is enabled
        /// @param async If true, the slot is invoked asynchronously
        void Connect_OnEnable(const typename Signal<>::Slot& slot, const bool async);

        /// @brief Connects a slot to be called when the widget is disabled
        /// @param async If true, the slot is invoked asynchronously
        void Connect_OnDisable(const typename Signal<>::Slot& slot, const bool async);

        /// @brief Disconnects a previously connected OnEnable slot
        void Disconnect_OnEnable(const typename Signal<>::Slot& slot);

        /// @brief Disconnects a previously connected OnDisable slot
        void Disconnect_OnDisable(const typename Signal<>::Slot& slot);

        /// @brief Sets the size of the widget, moving to it over the widget's size transition when one is set (SetTransition).
        ///        A container laying the widget out sets it at once
        void SetSize(const Vector3& size);

        /// @brief Returns the current size of the widget, midway while a transition runs
        Vector3 GetSize() const;

        /// @brief Sets the world position of the widget, moving to it over the widget's position transition when one is set.
        ///        A container laying the widget out sets it at once
        void SetPosition(const Vector3& position);

        /// @brief Returns the current world position of the widget, midway while a transition runs
        Vector3 GetPosition() const;

        /// @brief Sets the rotation of the widget in degrees. Turning to it over the widget's rotation transition when one is set. The 
        //         widget turns around its center, with everything in it. A container turns its widgets along
        void SetRotation(const Vector3& rotation);

        /// @brief Returns the current rotation of the widget, midway while a transition runs
        Vector3 GetRotation() const;

        /// @brief Turn the widget around one of its own axes between two angles, in degrees, run after run. RotateZ({ ._From = 0.0f,
        ///        ._To = 360.0f, ._Speed = 20.0f }) spins it for ever. The angles count from the rotation the widget was given,
        ///        and each rotation turns around the axes as the ones before it left them, as in a 3D modeling program. A motion
        ///        wins over the widget's own transition of the same value while it runs. With a state the motion runs while the
        ///        widget is in it (a Hover one while it's clicked too), starting over each time it enters it, and finishes its
        ///        run once it left it
        /// @bechaml setter
        void RotateX(const MotionRun& run);
        /// @bechaml setter
        void RotateX(const MotionRun& run, const ColorState state);
        /// @bechaml setter
        void RotateY(const MotionRun& run);
        /// @bechaml setter
        void RotateY(const MotionRun& run, const ColorState state);
        /// @bechaml setter
        void RotateZ(const MotionRun& run);
        /// @bechaml setter
        void RotateZ(const MotionRun& run, const ColorState state);

        /// @brief Scale the widget along one axis between two factors of its size, run after run, or while it's in the state
        /// @bechaml setter
        void ScaleX(const MotionRun& run);
        /// @bechaml setter
        void ScaleX(const MotionRun& run, const ColorState state);
        /// @bechaml setter
        void ScaleY(const MotionRun& run);
        /// @bechaml setter
        void ScaleY(const MotionRun& run, const ColorState state);
        /// @bechaml setter
        void ScaleZ(const MotionRun& run);
        /// @bechaml setter
        void ScaleZ(const MotionRun& run, const ColorState state);

        /// @brief Move the widget along one axis between two places, run after run, or while it's in the state. Inside an
        ///        Environment the places are its units, as the widget's placement. Elsewhere they count from where the widget's
        ///        container placed it, in pixels
        /// @bechaml setter
        void MoveX(const MotionRun& run);
        /// @bechaml setter
        void MoveX(const MotionRun& run, const ColorState state);
        /// @bechaml setter
        void MoveY(const MotionRun& run);
        /// @bechaml setter
        void MoveY(const MotionRun& run, const ColorState state);
        /// @bechaml setter
        void MoveZ(const MotionRun& run);
        /// @bechaml setter
        void MoveZ(const MotionRun& run, const ColorState state);

        /// @brief Removes every motion, so the widget shows its placement as it is again
        void ClearMotions();

        /// @brief Holds the widget's motions where they are, and resumes them from there
        /// @bechaml slot
        void StopMotions();
        /// @bechaml slot
        void StartMotions();

        /// @brief Holds the widget's motions from the start, as if StopMotions ran once they were set, until StartMotions. False resumes them
        void SetMotionsStopped(const bool stopped);

        /// @brief Returns whether the widget's motions are held (StopMotions, SetMotionsStopped)
        bool AreMotionsStopped() const;

        /// @brief Returns the widget's motions, which its container applies to its placement each frame
        const Motions& GetMotions() const;

        /// @brief Keeps the widget on another widget of its Environment, turned like it and set off by the offset in that
        ///        widget's own frame, motions included. The widget's own motions apply on top. Outside an Environment it does
        ///        nothing yet. An empty name stops following
        /// @bechaml setter
        void Follow(const WidgetFollow& follow);
        const WidgetFollow& GetFollow() const;

        /// @brief Keeps the widget turned toward the target every frame, as it or the eye moves. Another widget of its Environment
        ///        (or of its Node), or the camera. It turns after a Follow placed it. Its own rotation turns inside that, and its
        ///        motions on top. A Node turns everything in it. Outside an Environment and a Node it does nothing yet. A Widget
        ///        target with an empty name stops looking. The inversion mirrors the target along its axes (LookAtInversionMask)
        /// @bechaml setter
        void LookAt(const LookAtTarget& target, const LookAtInversionMask inversion = LookAtInversionMask::None);
        const LookAtTarget& GetLookAtTarget() const;
        LookAtInversionMask GetLookAtInversion() const;

        /// @brief Returns the widget's name
        const std::string& GetName() const final override;

        /// @brief Returns the widget this one is parented to, or nullptr when it hangs directly off a window
        const IHierarchyNode* GetParent() const final override;

        /// @brief Sets the widget's name.
        /// @bechaml internal
        void SetName(std::string_view name);

        /// @brief Returns the hash of the widget's path (Fnv1aHash of GetPath()), which finds it through WidgetRegistry::Find
        u32 GetPathHash() const;

        /// @brief Adds a flavor (StylingManager) after the ones the widget has. What its background, border and text don't
        ///        set themselves comes from the first of its flavors that sets it, then from .default, then from its built-in
        ///        look. "primary" and ".primary" are the same flavor; a flavor it has already keeps its place
        void AddFlavor(std::string_view name);

        /// @brief Removes a flavor
        void RemoveFlavor(std::string_view name);

        /// @brief Whether the widget has the flavor
        bool HasFlavor(std::string_view name) const;

        /// @brief Returns the widget's flavors, in order, as they were given
        const std::vector<std::string>& GetFlavors() const;

        /// @brief Sets what the widget is for beyond its type, as a mask, for the scopes inside the library's popups. A popup's
        ///        icon takes its scope's Button:icon entry (StyleAccessor). None by default
        /// @bechaml internal
        void SetStyleAccessors(const StyleAccessor accessors);

        /// @brief Returns what the widget is for beyond its type, for the scopes
        StyleAccessor GetStyleAccessors() const;

        /// @brief Returns the widget's type ID
        WidgetTypeID GetWidgetTypeID() const;

        /// @brief Returns the surface of the window that owns this widget
        Surface* GetParentWindow() const;

        /// @brief Enables or disables the widget, switching it to that state's colors, and emits OnEnable or OnDisable if emitSignal is set.
        ///        In a scene disabled by Scene::SetEnabled the widget stays disabled, and takes this state once the scene is enabled
        void SetEnabled(const bool enable, const bool emitSignal);

        /// @brief Returns whether the widget is currently enabled. By its own state and its scene's
        bool IsEnabled() const;

        /// @brief Marks the widget as holding no valid value: its parts that have Invalid colors show them, whatever the
        ///        pointer does, until it is marked valid again. Disabled still wins. Not invalid by default
        void SetInvalid(const bool isInvalid);

        /// @brief Returns whether the widget is marked invalid
        bool IsInvalid() const;

        /// @brief Sets whether the keys and controllers can select the widget. Each widget type sets its own default: A Button
        ///        can be selected, a Label can't
        void SetSelectable(const bool selectable);

        /// @brief Returns whether the keys and controllers can select the widget
        bool IsSelectable() const;

        /// @brief Returns the parent widget, cast to the given type
        template<typename T> T* GetParentWidget() const
        {
            return static_cast<T*>(_parentWidget);
        }

        void SetTooltipText(std::string_view text);

        /// @brief Returns the tooltip's text, empty until SetTooltipText
        std::string_view GetTooltipText() const;
        void ShowTooltip(const bool show);

        /// @brief Returns whether the tooltip shows while the widget is hovered
        bool IsTooltipShown() const;

        /// @brief Returns the widget's tooltip for styling (font, colors, corner radii), or nullptr until SetTooltipText created it
        Tooltip* GetTooltip() const;

        void AddContextMenuItem(std::string_view itemName, std::string_view node, std::string_view imagePath, std::string_view text, std::string_view note);
        void AddContextMenuNode(std::string_view newNodeName, std::string_view node);

        /// @brief Returns this widget's context menu, or nullptr if it has none.
        ContextMenu* GetContextMenu() const;

        /// @brief Sets how this widget's colors or corner radii move to new values, its hover and pressed colors included, in
        ///        place of its flavors' and the global default (Transitions::SetDefault): SetTransition(Colors | CornerRadii, { 200ms, EaseInOut })
        void SetTransition(const TransitionProperty properties, const Transition& transition);

        /// @brief Has these properties follow the widget's flavors, .default and the global default again
        void ResetTransition(const TransitionProperty properties);

        /// @brief Returns the transition one property follows: the widget's own, else its flavors' or .default's, else the global default
        Transition GetTransition(const TransitionProperty property) const;

        /// @brief Sets the gap between the border's inner edge and the background, per side: top, right, bottom, left, in pixels. The
        ///        background is then drawn at the widget's size less the border's width and the gap on each side, moving there over the
        ///        widget's border gap transition (SetTransition(TransitionProperty::BorderGap, ...)). Until it is set the background
        ///        spans the whole widget, under the border. Only widgets with a background and a border have one.
        ///        The gap set wins over the widget's flavors' (Flavor::SetBorderGap)
        void SetBorderGap(const Vector4& gap);

        /// @brief Leaves the border gap to the widget's flavors and .default; without one the background spans the whole widget again
        void ResetBorderGap();

        /// @brief Returns the gap shown between the border and the background, per side: top, right, bottom, left
        const Vector4& GetBorderGap() const;

    protected:
    //Identity
        std::string _name;
        u32 _pathHash { 0 }; //Fnv1aHash of the path, kept up to date by WidgetRegistry
        std::vector<std::string> _flavorNames {};
        std::vector<u32> _flavorHashes {}; //its scope's entries, then the same flavors, as the StylingManager keeps them. The styled parts read these
        IWidgetDecoration
            *_styledBackground { nullptr },
            *_styledBorder { nullptr };
        WidgetText* _styledText { nullptr };
        std::vector<IWidgetDecoration*> _styledSubParts {}; //the parts inside the widget its flavors style, given by useSubPartFlavors.
        std::vector<WidgetText*> _styledSubTexts {};
        std::vector<IStyledPart*> _styledOtherParts {}; //icons, the caret, the selection, item texts.
        Surface* _parentWindow { nullptr };
        IHierarchyNode* _parentWidget { nullptr };
        WidgetTypeID 
            _parentWidgetTypeID { WidgetTypeID::None },
            _widgetTypeID { WidgetTypeID::None };

    //Geometry
        Projection& _projection;
        Vector3
            _position { 0.0f },
            _size { 0.0f };
        Vector3 _rotation { 0.0f };

    //Logic
        ColorState _colorState { ColorState::Enabled };
        Signal<>
            _onEnable,
            _onEnableAsync,
            _onDisable,
            _onDisableAsync;
        bool
            _isEnabledFlag { true },
            _isOwnEnabled { true },
            _isInvalidFlag { false },
            _isSelectableFlag { false };

    // stuff
        std::unique_ptr<Tooltip> _tooltip; //no { nullptr }: with Tooltip only declared here, MSVC can't compile the initializer's cleanup
        std::unique_ptr<ContextMenu> _contextMenu;

        bool _enableTooltip { false };

        TransitionSettings _transitionSettings {}; //the elements registered by useTransitions read them, the tooltip and context menu too. The widget's own, its flavors' or .default's

        bool isPointInside(const Vector2& point) const;

        /// @brief Whether a point lies inside one of the widget's rectangles, such as a slider's indicator. Both are measured as
        ///        if the widget weren't tilted. Pass the point readPointer gives, aas well as the rectangle's own size, position and
        ///        rotation (a vertical slider's indicator is turned by 90 degrees). Never pass the widget's tilt here!
        bool isPointInsideRect(const Vector2& point, const Vector3& size, const Vector3& position, const Vector3& rotation) const;

        /// @brief Reads the mouse as this widget should see it. _Position is where the pointer meets the widget's untilted
        ///        layout, so a tilted widget's math stays that of an untilted one. _WindowPosition is the window point. Every
        ///        ancestor that is an IPointerFilter may hold the press back, replay it, or take the pointer away while it scrolls
        ///        In a world an EnvironmentView passes the pointer to, it is the pointer over the view, cast through its camera
        PointerState readPointer() const;

        /// @brief Whether the keys or a controller selected the widget and the selection shows. The widget shows it as hover
        bool isSelected() const;

        /// @brief This frame's changes of the confirm button for the widget, see SelectionPress. Its press is a click, as the
        ///        left mouse button's is
        SelectionPress readSelectionPress() const;

        /// @brief How far the arrow keys, a directional pad or the left stick push now while the widget is selected. Y upward
        ///        and at most 1 long. For moving something smoothly, where takeSelectionDirection steps
        Vector2 readSelectionMotion() const;

        /// @brief Whether node is one of the widget's ancestors
        bool isInside(const IHierarchyNode* node) const;

        /// @brief Where a point of the window lies in this widget's own untilted layout. Through the frame it last took the
        ///        pointer or drew in the point readPointer gives as _Position
        std::optional<Vector2> toOwnLayoutPoint(const Vector2& windowPoint) const;

        /// @brief The frame the widget last took the pointer or drew in, its own tilt included
        const Matrix4& getFrame() const { return _frame; }

        /// @brief change the cursor icon, such as the hand over a button. Call it every frame the mouse is over a widget to visualize an action can be performed. In a frame where no widget calls it, the cursor is the arrow.
        void requestCursorIcon(const PlatformBridge::CursorIcon icon) const;

        /// @brief Puts the widget in the given state. Its motions of the state start, and applyColors shows its colors
        void setColors(const ColorState state);

        /// @brief Switches the widget to the colors of the given state. Does nothing in a widget without colors per state.
        virtual void applyColors([[maybe_unused]] const ColorState state) {}

        /// @brief The state a widget shows with no pointer on it or pressing it. Enabled, or Disabled while it is
        ColorState getRestingColorState() const;

        /// @brief Called after the widget became enabled or disabled, by SetEnabled or its scene. A text box ends its edit here
        virtual void enabledChanged() {}

        /// @brief The widget's own reaction to the frame's input, after its tooltip and context menu. A container calls its widgets' Interact here.
        virtual void interact() {}

        /// @brief The widget's own per-frame work. A container calls its widgets' Update here, hidden ones included.
        virtual void update() {}

        /// @brief Offered a direction of the keys or a controller while the widget is selected, before the selection moves.
        /// @return Whether the widget used it itself, a Slider stepping its value for instance, so the selection stays
        virtual bool takeSelectionDirection([[maybe_unused]] const SelectionDirection direction) { return false; }

        /// @brief Offered the Back button while the widget is selected: Escape, or B on a controller
        /// @return Whether the widget used it, a ComboBox closing its list for instance
        virtual bool takeSelectionBack() { return false; }

        /// @brief Offered every widget inside this one that could be selected
        /// @return Whether it picks among them itself while it is selected (an ExtendedComboBox its rows for instance), so the selection doesn't stop at them
        virtual bool keepSelectionCandidate([[maybe_unused]] IWidget& widget) { return false; }

        /// @brief The widget inside this one that counts as selected along with it, nullptr for none. It is offered the
        ///        directions and Back first, and the confirm button clicks both
        virtual IWidget* getInnerSelection() const { return nullptr; }

        /// @brief Called on a container when the keys or a controller selected the given child of its, or a widget inside
        ///        that child. A ScrollView scrolls the child's cell into view, a Carousel turns it to the front
        /// @param widget The selected widget, or what holds it in this container's layout. The child itself or inside it
        virtual void bringChildIntoView([[maybe_unused]] const IWidget& child, [[maybe_unused]] const IWidget& widget) {}

        /// @brief Offered a direction on a container when the selected widget inside it didn't use it and nothing beside that widget (in the same child) lies that way
        /// @return The widget inside the container to select next. nullptr moves the selection as usual. A Carousel turns its ring to the next widget
        virtual IWidget* stepSelectionInside([[maybe_unused]] const IWidget& selected, [[maybe_unused]] const SelectionDirection direction) { return nullptr; }

        /// @brief The first widget inside this container that could be selected if it was shown. nullptr for none. A container that
        ///        isn't selected itself overrides it. Without it a Carousel skips the container
        virtual IWidget* findSelectableChild() { return nullptr; }

        /// @brief The widget itself if it can be selected, otherwise the first one inside it. nullptr when there is none
        static IWidget* findSelectableIn(IWidget* widget);

        /// @brief Whether the given widget or one inside it is selected and the selection shows
        static bool isSelectionInside(const IWidget& widget);

        /// @brief Whether another child of this container lies over the given one at a point of the window (bottom-up pixels)
        virtual bool isChildCoveredAt([[maybe_unused]] const IWidget& child, [[maybe_unused]] const Vector2& windowPoint) const { return false; }

        /// @brief The part of the widget the selection reaches, in its own layout. x and y its lower left corner, z and w its
        ///        size. The whole widget by default. A Tab's strip of fields, so its pages' widgets lie outside it
        virtual Vector4 getSelectionArea() const;

        /// @brief Takes the settings a widget type adds of its own through its flavors again. Its own value, else its first
        ///        flavor's, else the built-in one. Called whenever its flavors or a flavor changed, like the border gap
        virtual void resolveWidgetSettings() {}

        /// @brief Has the given elements follow this widget's transitions. Only for elements drawn once per frame: one drawn
        ///        again with other colors, like a Table's shared cell checkbox, would restart its transition at every draw.
        void useTransitions(std::initializer_list<FillStyle*> elements);

        /// @brief Registers the background SetBorderGap moves inward and the border whose width it moves past, and links the
        ///        two, so each can draw the other's glow over itself. Called once, by the constructors of widgets with both
        void useBorderGap(Background* background, Border* border);

        /// @brief Lets the widget set its parts' built-in look (SetBuiltInColors, SetBuiltInWidth, ...), which its flavors
        ///        and its own settings override
        static StyleKey styleKey();

        /// @brief Has the widget's flavors style its background, border and text; nullptr for a part it doesn't have.
        ///        Called once in the constructor. Parts not handed over take their own values and their built-in look only
        void useFlavors(IWidgetDecoration* background, IWidgetDecoration* border, WidgetText* text);

        /// @brief Has the widget's flavors style a part inside it too, as the flavors' part at stylePart: an indicator's background
        ///        (StylePart::IndicatorBackground), a list's highlight. Called once per part by the widget's constructor.
        void useSubPartFlavors(IWidgetDecoration& part, const StylePart stylePart);
        void useSubPartFlavors(WidgetText& text, const StylePart stylePart);
        void useSubPartFlavors(IStyledPart& part, const StylePart stylePart);

        /// @brief Takes the size: stores it and fits whatever the widget draws to it. so what the widget resizes along with itself follows at once.
        virtual void applySize(const Vector3& size);

        /// @brief Takes the position as applySize does the size.
        virtual void applyPosition(const Vector3& position);

        /// @brief Takes the rotation on, as applySize does the size. The widget's parts never take it. They are laid out untilted
        ///        and the frame turns them with getTilt()
        virtual void applyRotation(const Vector3& rotation);

        /// @brief The matrix that tilts the widget's untilted layout by its rotation around its center. The identity remains unrotated
        Matrix4 getTilt() const;

        /// @brief Whether a container re-places the widget each frame. It has motions, follows a widget or looks at something
        static bool isPlacedEachFrame(const IWidget& widget);

        /// @brief Whether the widget looks at something (LookAt)
        static bool isLooking(const IWidget& widget);

        /// @brief The rotation in degrees that turns a widget's front along the direction, mirrored along the inversion's axes,
        ///        upright, with its own rotation turned inside that. Both in its container's frame. Its own rotation alone
        ///        without a direction
        static Vector3 getLookingRotation(const Vector3& direction, const Vector3& ownRotation, const LookAtInversionMask inversion);

        /// @brief The angle in degrees the widget's shape leans by (IWidgetDecoration::SetSkew), so presses land on the shape as
        ///        drawn. 0 unless the widget gives its background's
        virtual f32 getShapeSkew() const;

        /// @brief The size of what the widget draws around its center. The pointer and the selection only reach this part. The shape is a aquare by default
        virtual Vector2 getShapeSize() const;

        /// @brief Where a point of the window (bottom-up pixels) lies in an untilted layout drawn through the given frame. The
        ///        view through the point meets the layout's plane at the widget's depth
        std::optional<Vector2> toLayoutPoint(const Vector2& windowPoint, const Matrix4& frame) const;

        /// @brief The view through a point of the window (bottom-up pixels) in the widget's own untilted layout, as drawn
        ///        through its frame. Where it starts at the near end of the view-span and where it ends at the far one
        std::pair<Vector3, Vector3> toOwnLayoutRay(const Vector2& windowPoint) const;

    private:
        /// @brief The view through a point of the window in an untilted layout drawn through the given frame, from its near
        ///        to its far end
        std::pair<Vector3, Vector3> toLayoutRay(const Vector2& windowPoint, const Matrix4& frame) const;

        void updateTooltip();
        void updateContextMenu();

        /// @brief Offers the widget to its docking group's selection with its rectangle as the window shows it, while it is selectable and enabled
        void offerForSelection();

        /// @brief How the ScrollViews around the widget show it, whose rectangle in the window is the given one
        SelectionView findSelectionView(const SelectionArea& area) const;

        /// @brief Returns the selection area as the window shows it, in its pixels with y running upward. Nothing while it reaches behind the eye
        std::optional<SelectionArea> getWindowArea() const;

        /// @brief Takes the state the widget's own and its scene's give it, when that changed since it last did
        void followSceneEnabled();

        /// @brief Shows a state: switches the colors, emits OnEnable or OnDisable if emitSignal, and calls enabledChanged on a change
        void applyEnabled(const bool enabled, const bool emitSignal);

        /// @brief The scene the widget is in, or nullptr outside one
        const Scene* findScene() const;

        /// @brief Puts the flavors the parts read together again, when the widget's scope, type or accessors changed since:
        ///        its scope's entries, then its own flavors (StylingManager::composeFlavorHashes).
        void followStyleScope();

        /// @brief Puts the flavors the parts read together again: _flavorHashes from the scope and _flavorNames
        void composeFlavors();

        /// @brief The hash of the Aesthetic the widget takes. Its scene's, else its window's. 0 for none
        u32 findAestheticHash() const;

        /// @brief Has the styled parts take their values again: the widget's flavors changed
        void restyleParts();

        /// @brief Takes the transitions and the border gap through the flavors again when they changed since it last did
        void followFlavors();

        /// @brief Shows per property the widget's own transition, else its flavors' or .default's
        void resolveTransitions();

        /// @brief Shows the widget's own border gap, else its flavors' or .default's, else none; moves there when it changed
        void resolveBorderGap();

        /// @brief Takes its flavors' size while nothing has set its size yet. Not the widget itself, nor a container laying it out
        void resolveFlavorSize();

        /// @brief Runs the motions its flavors and .default give it beside its own, which win over theirs
        void resolveFlavorMotions();

        /// @brief Moves to the size as SetSize does, without counting as setting it, so a flavor's size gives way to a later one
        void resize(const Vector3& size);

        /// @brief Applies the shown size, position, rotation and opacity while their transitions run, the targets once they arrive.
        void updateGeometry();

        /// @brief Shows the motions on the size, rotation and position the widget was given, the transitions' targets. An
        ///        Environment places its widgets with their motions itself
        void applyMotions();
        /// @brief Applies the shown background inset while its transition runs, and moves it again when the border's width changed
        void updateBorderGap();

        /// @brief Moves the background to the border's width plus the gap inside the widget's edges, over the border gap
        ///        transition when animate is set, otherwise at once
        void setBackgroundInset(const bool animate);

        /// @brief Returns the registered border's width, 0 without one
        f32 getGapBorderWidth() const;

        /// @brief Tells the border whether a gap above 0 lies between it and the background, for its inward glow
        void updateBorderInwardGlow();

        /// @brief Applies the pointer filters from the outermost container down to the closest one. Each container then adjusts
        ///        what the containers above it already let through. An inner ScrollView only ever sees a press its outer one passed on.
        ///        An outer one that scrolls keeps the pointer captured whatever the inner one does. Each learns which widget reads it.
        ///        Those above top are left out, as for a world an EnvironmentView passes the pointer to: they are in another window
        static void filterThroughAncestors(const IHierarchyNode* node, const IHierarchyNode* reader, PointerState& pointer, const IHierarchyNode* top);

        /// @brief The pointer over an EnvironmentView, cast through its camera into the world this widget is in
        PointerState readPointerThroughView(const Vector2& windowPoint, const IHierarchyNode* world) const;

        //Freed with the widget, which empties every WidgetReference to it
        std::shared_ptr<const bool> _lifetimeToken { std::make_shared<const bool>(true) };

    //Geometry transitions: _size, _position and _rotation hold what is shown, these where it is going
        TransitionValue<Vector3>
            _sizeTransition,
            _positionTransition,
            _rotationTransition;
        bool
            _hasUpdated { false }, //geometry set before the first Update applies at once
            _isResizing { false },
            _isMoving { false },
            _isTurning { false };

        Matrix4 _frame {}; //the frame the widget last took the pointer or drew in (its own tilt included) for readPointer

    //Opacity: _opacity is drawn, _opacityTransition where it is going
        f32 _opacity { 1.0f };
        TransitionValue<f32> _opacityTransition;
        bool _isFading { false };

    //Flavors: what the widget sets on itself, the shown values are _transitionSettings and _borderGap
        TransitionSettings _ownTransitions {};
        std::optional<Vector4> _ownBorderGap {};
        u32 _styleGeneration { 0 }; //the StylingManager's generation the flavors were last taken at
        StyleAccessor _styleAccessors { StyleAccessor::None };
        StyleScope _composedScope { StyleScope::None }; //what _flavorHashes was last put together for
        u32 _composedAesthetic { 0 };
        WidgetTypeID _composedType { WidgetTypeID::None };
        StyleAccessor _composedAccessors { StyleAccessor::None };
        bool
            _isFlavorComposed { false },
            _isSizeSet { false };

    //Motions
        Motions _motions {};
        WidgetFollow _follow {};
        LookAtTarget _lookAtTarget {};
        LookAtInversionMask _lookAtInversion { LookAtInversionMask::None };

    //Border gap: _borderGap is what shows, the background is drawn inside _backgroundInset (the border's width and the gap)
        Background* _gapBackground { nullptr };
        Border* _gapBorder { nullptr };
        Vector4 _borderGap { 0.0f };
        TransitionValue<Vector4> _backgroundInset;
        f32 _gapBorderWidth { 0.0f }; //the border's width the inset was worked out with.
        bool
            _hasBorderGap { false },
            _isInsetMoving { false };
    };
}