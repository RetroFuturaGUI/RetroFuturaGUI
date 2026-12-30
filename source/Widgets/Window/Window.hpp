#pragma once
#include "IncludeHelper.hpp"
#include "Label.hpp"
#include "Image.hpp"
#include "Lasagna.hpp"
#include "Background.hpp"
#include "Border.hpp"
#include "ShapeCut.hpp"
#include "IHierarchyNode.hpp"
#include "IPointerFilter.hpp"
#include "IPopup.hpp"
#include "ValueField.hpp"
#include "DockEdge.hpp"
#include "Signal.hpp"
#include "CursorIcon.hpp"
#include "Surface.hpp"
#include "ScreenManager.hpp"
#include "Selection.hpp"
#include "WidgetReference.hpp"
#include "Controllers.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <filesystem>
#include <list>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace RetroFuturaGUI
{
    class FileExplorer;
    struct FileExplorerRequest;
    class MessagePopup;
    template<typename... Ts> class ValuePopup;
    class Scene;
    class WindowTab;

    /// @brief An axis-aligned region of the window in projection space, with its origin at the bottom-left corner. Widgets take their position as a centre, so GetCenter() converts.
    struct ScreenRect
    {
        Vector2
            _Origin { 0.0f },
            _Extent { 0.0f };

        Vector2 GetCenter() const
        {
            return _Origin + _Extent * 0.5f;
        }
    };

    class Window final : public IHierarchyNode, public IPointerFilter
    {
    public:
        /// @brief Creates a native window (a Surface) with the given title and size.
        Window(std::string_view name, const i32 width, const i32 height);
        Window() = delete;
        Window(const Window&) = delete;
        Window(Window&&) = delete;
        auto operator =(const Window&) = delete;
        auto operator =(Window&&) = delete;
        /// @brief Destroys the native window. The widgets of its scenes have to be gone by then, and destroyed with this window's context current.
        ~Window();

    //Native window
        /// @brief Returns whether the user has requested the window be closed. A window under a popup drops the request and
        ///        stays open, like a native window under a modal dialog.
        bool WindowShouldClose();

        /// @brief Makes the window's GL context current, reads the mouse, handles resizing and dropped files, and has the root
        ///        Lasagna's and the scenes' widgets react to the frame's input, then its popups'. Call it once per frame for every
        ///        window before any of them draws.
        void Interact();

        /// @brief Makes the window's GL context current and has the root Lasagna's and the scenes' widgets do their per-frame work, then its popups'. Call it once per frame for every window (even hidden ones) between Interact and Draw. A window that was hidden then draws without transitions, so it shows at once what changed meanwhile.
        void Update();

        /// @brief Makes the window's GL context current and draws the window's background, its root Lasagna and its scenes, then
        ///        follows docking and draws its popups, and closes the top one if it was asked to. Update ran before it.
        void Draw();

        /// @brief Sets the window's width and height.
        void SetWindowSize(i32 width, i32 height);

        /// @brief Returns the window's width and height. While in a tab, the ones it takes again once out of it
        IntVector2 GetWindowSize() const;

        /// @brief Sets the window's width.
        void SetWidth(i32 width);

        /// @brief Returns the window's width. While in a tab, the one it takes again once out of it
        i32 GetWidth() const;

        /// @brief Sets the window's height.
        void SetHeight(i32 height);

        /// @brief Returns the window's height. While in a tab, the one it takes again once out of it
        i32 GetHeight() const;

        /// @brief Sets the window's native title, the one the taskbar and the window switcher show. A title drawn inside the window belongs to whichever scene draws it.
        /// @bechaml name Title
        void SetWindowTitle(std::string_view title);

        /// @brief Returns the window's own title, the one SetWindowTitle set
        const std::string& GetWindowTitle() const;

        /// @brief Returns the title the window shows: that of the last of its scenes in the draw order that has one
        ///        (Scene::SetTitle), else its own. The native title bar shows it, and each scene hears of it (Scene::OnTitleChange)
        const std::string& GetShownTitle() const;

        /// @brief Returns the surface the window draws into
        Surface* GetSurface() const;

        /// @brief Returns the window's projection.
        Projection* GetProjection() const;

        /// @brief Returns the window's name.
        const std::string& GetName() const override;

        /// @brief Returns nullptr: a window is always the root of its path.
        const IHierarchyNode* GetParent() const override;

        /// @brief Maximizes the window, or restores it to its previous size and position if it is maximized already
        /// @bechaml slot
        /// @bechaml name Maximize
        void ToggleMaximize();

        /// @brief Minimizes the window to the taskbar
        /// @bechaml slot
        void Minimize();

        /// @brief Asks the window to close, as its close button does: the main loop ends once it sees the request
        /// @bechaml slot
        void CloseWindow();

        /// @brief Returns whether the window is maximized. The surface is asked each time rather than a flag being kept, so the answer cannot drift from the real window
        bool IsMaximized() const;

        /// @brief Returns the window that drives the given surface, or nullptr when there is none
        static Window* FromSurface(Surface* surface);

    //Input
        /// @brief Asks for the icon the mouse cursor shows this frame, over the current window
        static void RequestCursorIcon(Surface* surface, const PlatformBridge::CursorIcon icon);

        /// @brief Fills in the frame's wheel and pinch for a widget in the given window
        static void ReadWheel(Surface* surface, PointerState& pointer);

        /// @brief Takes parts of this frame's wheel and pinch, so the widgets read after this one, like the containers around it
        static void TakeWheel(Surface* surface, const WheelParts parts);

        /// @brief Returns the native window keyboard input arrives at: the host's while this window is docked into a WindowTab,
        ///        since its own native window is hidden then and never has the focus, otherwise its own.
        Surface* GetKeyboardWindow() const;

        /// @brief Makes key presses arrive at this window
        void TakeKeyboardInput() const;

        /// @brief The native window keyboard input for the given surface's widgets arrives at, see GetKeyboardWindow. Widgets
        ///        only hold the surface, so they ask through this. A surface without a Window answers for itself
        static Surface* KeyboardWindowOf(Surface* surface);

        /// @brief Takes all interactions away from this window's widgets while a popup lies over it
        void FilterPointer(PointerState& pointer, const IHierarchyNode* reader) const override;

        /// @brief Connects a slot to files dropped on the window, from another program or another of the app's windows: their
        ///        UTF-8 paths, and where the pointer was, in window coordinates. Sent from the next Interact, never from inside the
        ///        system's message handling. A window under a popup takes no drops, like a window under a native modal dialog.
        void Connect_OnFilesDropped(const typename Signal<std::vector<std::string>, Vector2>::Slot& slot, const bool async);

        void Disconnect_OnFilesDropped(const typename Signal<std::vector<std::string>, Vector2>::Slot& slot);

    //Selection
        /// @brief Returns the widget the keys or a controller selected in this window's docking group, or nullptr. While the
        ///        mouse is in the foreground it stays selected (only hidden)
        IWidget* GetSelectedWidget() const;

        /// @brief Returns the kind of device that took the last input
        static InputDevice GetForegroundInputDevice();

        /// @brief Returns the ID of the controller that took the last input (PlatformBridge::Controllers::GetController()), while
        ///        GetForegroundInputDevice() returns InputDevice::Controller
        static u32 GetForegroundControllerId();

        /// @brief Connects a slot called when another kind of device or another controller took the input, so an app can show
        ///        that device's button pictures
        /// @param async If true, the slot is invoked asynchronously
        static void Connect_OnForegroundInputDeviceChanged(const typename Signal<>::Slot& slot, const bool async);

        static void Disconnect_OnForegroundInputDeviceChanged(const typename Signal<>::Slot& slot);

    //Layout and drawing
        /// @brief Returns the window's background. Docking squares the corners of the radii set on it where windows meet, see
        ///        EnableSquaredCornersWhenDocked
        Background& GetBackground();

        /// @brief Returns the window's background
        const Background& GetBackground() const;

        /// @brief Returns the window's border. Docking squares the corners of the radii set on it where windows meet, see
        ///        EnableSquaredCornersWhenDocked
        Border& GetBorder();

        /// @brief Returns the window's border
        const Border& GetBorder() const;

        /// @brief Returns the OpenGL texture ID of the background image, if one is set.
        i32 GetBackgroundImageId() const;

        /// @brief Sets the Lasagna used to lay out the window's content. It is fitted into the client area left over once every docked scene has reserved its strip.
        /// @bechaml internal
        void SetLasagna(Lasagna* lasagna);

        /// @brief Returns the Lasagna laying out the window's content, nullptr for none
        Lasagna* GetLasagna() const;

        /// @brief Adds a scene to the window's draw order, after the ones already added. Docked scenes reserve space in this order, so the first one to claim an edge also owns the corner where two claims meet.
        void AddScene(Scene* scene);

        /// @brief Adds a scene at the given place in the draw order, as AddScene does at the end: a scene that replaces another
        ///        takes its place, so the docked scenes keep their strips. An index past the end adds it last.
        void InsertScene(Scene* scene, const uSize index);

        /// @brief Removes a scene from the window's draw order, leaving the order of the rest intact.
        void RemoveScene(Scene* scene);

        /// @brief Recomputes the client area and re-lays out the root Lasagna and every scene. Called automatically on resize and whenever a scene changes what it reserves.
        void UpdateLayout();

        /// @brief The client area left after every docked scene took its share.
        const ScreenRect& GetClientRect() const;

        /// @brief Shows the window's content in perspective of the eye viewingDistance pixels in front of the window's center. What
        ///        is tilted or lies further back shrinks toward the middle, while the screen plane stays pixel-exact. Layouts stack
        ///        flat (Projection::GetDepth), so only what is meant to be 3D shows depth
        void SetPerspective(const f32 viewingDistance);

        /// @brief Shows the window's content flat (default), and lays the content out again
        void SetOrthographic();

        /// @brief Returns the radii the background is drawn with: the ones set on it, with the corners where docked windows meet
        ///        squared. A widget lining the window's edge, such as a window bar, can match its own corners to them
        Vector4 GetDrawnCornerRadii() const;

        /// @brief Returns the shape the background is drawn in, in window pixels: its center, size, the radii it shows now (squared
        ///        where docked windows meet, mid-transition included) and its cut corners. What the window's content is cut to
        CutShape GetBackgroundShape() const;

        /// @brief Sets how the background's and the border's colors or corner radii move to new values, squaring when docked included, in place of the window's flavors' and the global default (Transitions::SetDefault)
        void SetTransition(const TransitionProperty properties, const Transition& transition);

        /// @brief Has these properties follow the window's flavors, .default and the global default again
        void ResetTransition(const TransitionProperty properties);

        /// @brief Returns the transition one property follows: the window's own, else its flavors' or .default's, else the global default
        Transition GetTransition(const TransitionProperty property) const;

        /// @brief Adds a flavor (StylingManager) after the ones the window has. What the window's background and border and its
        ///        transitions don't set themselves comes from the first of its flavors that sets it, then from .default, then from
        ///        the window's built-in look, as with a widget (IWidget::AddFlavor). A flavor it has already keeps its place
        void AddFlavor(std::string_view name);

        /// @brief Removes a flavor
        void RemoveFlavor(std::string_view name);

        /// @brief Whether the window has the flavor
        bool HasFlavor(std::string_view name) const;

        /// @brief Returns the window's flavors, in order, as they were given
        const std::vector<std::string>& GetFlavors() const;

        /// @brief Styles the window and the widgets of its scenes that name no Aesthetic of their own (Scene::SetAesthetic) with
        ///        an Aesthetic's entries by type (StylingManager::GetAesthetic), after their own flavors. The popups it opens take
        ///        it too. An empty name takes it away. None by default
        void SetAesthetic(std::string_view name);

        /// @brief Returns the name of the window's Aesthetic, empty for none
        const std::string& GetAesthetic() const;

    //Docking
        /// @brief Docks a window to one of this window's edges, after the ones already docked there. The windows on one edge
        ///        share its whole length, minus the docking padding between them, and keep their own depth. From then on the
        ///        group moves together: moving or resizing any of its windows carries the others along.
        /// @return false when the window is null, this window, already has a host (the window it is docked to), or is this
        ///        window's host or a host further up.
        bool DockWindow(Window* window, const DockEdge edge);

        /// @brief Takes this window out of its docking group. It leaves the window it is docked to, whose other docked windows
        ///        grow to fill the gap, and lets go of the windows docked to it where they are. Every window that stops being
        ///        docked gets back the length it had before. A window docked into a WindowTab leaves the tab.
        /// @bechaml slot
        void Undock();

        /// @brief Returns whether this window is docked to another window or has windows docked to it.
        bool IsDocked() const;

        /// @brief Sets the gap this window keeps to the windows it is docked with. The windows on one edge, and the window whose
        ///        edge it is, all keep the largest padding among them, so it doesn't matter which window was docked onto which.
        ///        A gap that changes is shared by the windows on both sides of it. Each gives up half of the change on that axis,
        ///        so the group's outer edges stay where they are.
        void SetDockingPadding(const f32 padding);

        /// @brief Returns the gap this window asks to keep to the windows it is docked with
        f32 GetDockingPadding() const;

        /// @brief Sets, for every window, whether the corners where docked windows meet are squared.
        static void EnableSquaredCornersWhenDocked(const bool enable);

        /// @brief Returns whether the corners where docked windows meet are squared, for every window
        static bool AreCornersSquaredWhenDocked();

        /// @brief Sets the gap between the window's frame and its scenes in pixels
        void SetBorderGap(const f32 gap);

        f32 GetBorderGap() const;

    //Dragging to dock
        /// @brief Tells the window that the user started dragging it, from a window bar. While it is docked to nothing, dragging
        ///        it near another window's edge shows a translucent preview of where it would dock, and letting go docks it there.
        void BeginDrag();

        /// @brief Tells the window that the drag ended. It docks where the preview showed, if a preview was showing.
        void EndDrag();

    //Popups
        /// @brief Opens a popup over this window and takes ownership of it. A window has one popup stack: a popup opened from a
        ///        popup's window goes on top of the same stack. Only the top popup is interactiable
        /// @return false when the popup is null or already open, or when this is the window of a popup that isn't open yet.
        bool PushPopup(std::unique_ptr<IPopup> popup);

        /// @brief Opens one of the library's own popups over this window, as PushPopup does. Message, Warning and Error show the
        ///        kind in the bar, an icon, the summary in bold on one line and the description wrapped below it. OK and Enter
        ///        close it (Connect_OnResult), the bar's close button and Escape dismiss it (Connect_OnDismiss)
        /// @return The popup, to connect its signals, until it closes; nullptr when it couldn't open. Value and File aren't built yet
        MessagePopup* OpenPopup(const PopupTypes type, std::string_view summary, std::string_view description);

        /// @brief Opens a popup asking for values, one field each (PopupTypes::Value. Any other kind opens nothing). OK and Enter
        ///        close it once every field is valid, handing the values to Connect_OnResult in the fields' order; Cancel, the
        ///        bar's close button and Escape dismiss it. Defined in ValuePopup.hpp, which a caller includes
        /// @return The popup, to connect its signals, until it closes. nullptr when it couldn't open
        template<ValueFieldType... Fs>
        ValuePopup<ValueResultOf<Fs>...>* OpenPopup(const PopupTypes type, std::string_view title, std::string_view description, const ValueField<Fs>&... fields);

        /// @brief Opens the FileExplorer (PopupTypes::File; any other kind opens nothing) as the request describes. Its title,
        ///        size, start folder, flags, extensions or named filters and font. Its result is the chosen paths
        ///        (Connect_OnResult). Cancel, the bar's close button and Escape dismiss it. FileExplorer.hpp defines the request.
        /// @return The explorer, to connect its signals, until it closes; nullptr when it couldn't open
        FileExplorer* OpenPopup(const PopupTypes type, const FileExplorerRequest& request);

        /// @brief Pushes a popup as PushPopup does, styled with the Aesthetic of the scene that opens it (Scene::SetAesthetic). A
        ///        scene without one leaves the popup this window's, as PushPopup does
        bool PushPopup(const Scene& opener, std::unique_ptr<IPopup> popup);

        /// @brief Opens a message popup as OpenPopup does, styled with the Aesthetic of the scene that opens it
        MessagePopup* OpenPopup(const Scene& opener, const PopupTypes type, std::string_view summary, std::string_view description);

        /// @brief Opens a value popup as OpenPopup does, styled with the Aesthetic of the scene that opens it. Defined in
        ///        ValuePopup.hpp
        template<ValueFieldType... Fs>
        ValuePopup<ValueResultOf<Fs>...>* OpenPopup(const Scene& opener, const PopupTypes type, std::string_view title, std::string_view description, const ValueField<Fs>&... fields);

        /// @brief Opens the FileExplorer as OpenPopup does, styled with the Aesthetic of the scene that opens it
        FileExplorer* OpenPopup(const Scene& opener, const PopupTypes type, const FileExplorerRequest& request);

        /// @brief Returns whether popups are open over this window.
        bool HasPopups() const;

        /// @brief Returns whether a popup lies over this window
        bool IsBlockedByPopup() const;

    //Tabs
        /// @brief Returns whether this window is docked into a WindowTab.
        bool IsInTab() const;

    //Screens
        /// @brief Returns the screen holding the window's middle, or nullptr when it lies on none
        const Screen* GetScreen() const;

        /// @brief Returns the window's rectangle on its screen, in that screen's pixels from its top-left corner
        ScreenRectangle GetScreenRectangle() const;

        /// @brief Connects a slot called when the window moved to another screen, or its screen turned or changed resolution
        /// @param async If true, the slot is invoked asynchronously
        void Connect_OnScreenChange(const typename Signal<>::Slot& slot, const bool async);

        void Disconnect_OnScreenChange(const typename Signal<>::Slot& slot);

    //Layout file
        /// @brief Sets the file the windows' layout is kept in
        static void SetLayoutFile(std::string_view path);

        /// @brief Returns the file the windows' layout is kept in
        static const std::string& GetLayoutFile();

        /// @brief Writes the layout file 
        static void SaveLayout();

    private:
        /// @brief What a window is for. Docking previews and popups' windows start hidden and stay out of docking and the window list.
        enum class WindowRole : u8
        {
            Normal,
            DockPreview, //a bare translucent window that stays out of input, and only shows while a dragged window is near an edge it can dock to
            Popup, //an IPopup's window
            Companion //fills another screen for the window it goes with, such as Fishtank VR's room there
        };

        enum class ResizeEdge : u32
        {
            None,
            Left,
            Right,
            Top,
            Bottom,
            TopLeft,
            TopRight,
            BottomLeft,
            BottomRight
        };

        /// @brief Files dropped on the window, kept until the next Interact sends them.
        struct DroppedFiles
        {
            std::vector<std::string> _Paths {};
            Vector2 _Position { 0.0f }; //window coordinates
        };

        /// @brief A screen rectangle in screen coordinates, y running downward: where a window is, or would be once docked.
        struct DockRect
        {
            IntVector2
                _Position { 0 },
                _Size { 0 };
        };

        /// @brief A window of a docking group and the gaps on its edges, Top, Right, Bottom, Left, as SetDockingPadding found them
        struct EdgeGaps
        {
            Window* _Window { nullptr };
            std::array<i32, 4> _Gaps {};
        };

        /// @brief Where a dragged window docks when it is let go, if anywhere.
        struct DockSnap
        {
            Window* _Target { nullptr };
            DockEdge _Edge { DockEdge::Top };
            uSize _Index { 0 }; //its place among the windows already docked to that edge, or among a WindowTab's fields
            WindowTab* _Tab { nullptr }; //set when it drops into one of the target's WindowTabs instead, at _Index
        };

        /// @brief A widget the selection can reach as it interacted in a frame. As well as where it lies on the screen (y running downward)
        struct SelectionCandidate
        {
            WidgetReference<IWidget> _Widget {};
            const Window* _Group { nullptr }; //the root of its window's docking group
            const Window* _Window { nullptr }; //the window its keys arrive at
            u32 _Priority { 0 }; //Tab's order, lower first. The window's own widgets, its scenes in their order, then those docked to an edge, like a title bar
            Vector2
                _Min { 0.0f },
                _Max { 0.0f };
            const IWidget* _Prefab { nullptr }; //the innermost prefab around it. Only compared as it may be gone by the next frame
            Vector2
                _PrefabMin { 0.0f },
                _PrefabMax { 0.0f };
            SelectionView _View {};
        };

        /// @brief What the keys and controllers did this frame
        struct SelectionInput
        {
            SelectionDirection _Direction { SelectionDirection::None };
            InputDevice _Device { InputDevice::Mouse };
            u32 _ControllerId { 0 };
            i32 _WindowStep { 0 }; //1: next window, -1: previous one
            bool
                _IsUsed { false }, //a direction, Tab, a window button, confirm or Back pressed
                _IsNextWidget { false }, //Tab.
                _IsFromWiiRemote { false }, //the direction which moves on into another window past the group's edge
                _IsConfirmStart { false },
                _IsConfirmDown { false },
                _IsBackPressed { false }; //Escape or B
        };

        /// @brief One controller's buttons and stick as the selection reads them, by what is printed on them
        struct ControllerReading
        {
            SelectionDirection _Direction { SelectionDirection::None };
            bool
                _IsConfirmDown { false }, //A.
                _IsBackPressed { false }, //B, this frame.
                _IsNextWindowPressed { false }, //Y, this frame.
                _IsPreviousWindowPressed { false }; //X, this frame.
        };

    //Native window
        /// @brief Creates a window in the given role.
        Window(std::string_view name, const i32 width, const i32 height, const WindowRole role);

        void createWindow();

        /// @brief Every window except docking previews and popups' windows, so a dragged window can find the ones it could dock
        ///        to. Never destroyed, so a window destroyed late in shutdown can still take itself off it.
        static std::vector<Window*>& getAllWindows();

        /// @brief Whether the system doesn't show the window now: minimized, or not shown yet. A window in a tab never counts,
        ///        since its own native window is always hidden; whether its tab shows is told by whether it was drawn.
        bool isHiddenOnScreen() const;

        /// @brief Fades the native window in over its Opacity transition: from transparent while it isn't shown yet, else from
        ///        where a fade out has got to.
        void fadeIn();

        /// @brief Fades the native window out over its Opacity transition, at once without one.
        void fadeOut();

        /// @brief Whether the native window has faded out.
        bool isFadedOut() const;

        /// @brief Gives the native window the opacity shown now, when it changed.
        void applyOpacity();

    //Input
        /// @brief Reads the mouse for this frame: whether it reaches this window and where the cursor is. Then sets the cursor, and starts or ends a resize on a press or release.
        void pollInput();

        /// @brief Whether this window is the topmost one under the cursor, of any application's.
        bool isUnderMouse() const;
        bool getCursorPosition(i32& x, i32& y) const;
        void setCursorPosition();
        void setCursorIcon();
        /// @brief Starts a resize on a press near an edge, and ends it on the release
        void setResizeState(const bool isPressed);
        void resize();

        /// @brief The edge or corner a press at the given window coordinates would resize, or None.
        ResizeEdge resizeEdgeAt(const f64 x, const f64 y) const;

        /// @brief Whether that edge may be resized. A docked window's host decides its length and where its near edge sits, so
        ///        only its far edge is left.
        bool canResize(const ResizeEdge edge) const;

        /// @brief The surface's drop callback. Keeps the drop for the next Interact
        static void dropCallback(Surface* surface, const int pathCount, const char* paths[]);

        /// @brief Sends the files dropped since the last frame, unless a popup lies over the window.
        void emitDroppedFiles();

        /// @brief Has the root Lasagna's and the shown scenes' widgets react to the frame's input, in the order they draw.
        void interactContent();

        /// @brief Has the root Lasagna react to the frame's input, when the window has one.
        void interactLasagna();

    //Selection
        /// @brief Reads the frame's selection input once before any widget interacts. Puts the device used last in the foreground,
        ///        moves the selection of the docking group in front and follows the confirm button. Called from the first window's Interact
        static void followSelection();

        /// @brief The window the keys and controllers act on. The app's window in front or the top popup's window over it.
        ///        nullptr while another program is in front
        static Window* findFrontWindow();

        /// @brief Whether the mouse was used this frame. Moved, pressed or turned its wheel. A held button keeps it in the foreground
        static bool isMouseUsed();

        /// @brief Whether the cursor moved on the screen since the frame before
        static bool isCursorMoved();

        /// @brief The arrow key pressed this frame, or repeated by the system while held. None without one
        static SelectionDirection readKeyDirection();

        /// @brief Reads the selection keys, when keysAllowed, and the controllers, when controllersAllowed. Keeps the state of
        ///        the confirm keys and buttons whether or not they are allowed, so a key held from typing never counts as a press.
        ///        Escape counts as Back only while backKeyAllowed. A popup in front takes it itself, see IPopup::takeBack
        static SelectionInput readSelectionInput(const bool keysAllowed, const bool controllersAllowed, const bool backKeyAllowed);

        /// @brief Reads a controller's directional pad, stick and the buttons labelled A, B, X and Y, wherever its kind has them. A Wii Remote has no X and Y
        static ControllerReading readController(const PlatformBridge::Controller& controller);

        /// @brief The direction a stick is pushed in snapped to its larger axis. None within the dead zone
        static SelectionDirection snapStick(const Vector2& stick);

        /// @brief The direction of the first of a directional pad's arrows held down. None without one
        static SelectionDirection toDirection(const bool up, const bool down, const bool left, const bool right);

        /// @brief Offers the direction to the group's selected widget, which may use it itself. Otherwise moves the selection,
        ///        and a Wii Remote's on into another window when nothing in the group lies that way
        void followDirection(const SelectionDirection direction, const bool isFromWiiRemote);

        /// @brief Offers Back to the group's selected widget. When it doesn't take it and front is a popup's window, the popup
        ///        takes it as it takes Escape
        void followBack(Window* front);

        /// @brief The popup whose window this is, when it is the top one of its stack. nullptr otherwise
        IPopup* findTopPopupOfWindow() const;

        /// @brief The group's selected widget while it interacted last frame, so it can be seen and used. nullptr otherwise.
        IWidget* findOfferedSelectedWidget() const;

        /// @brief Returns the selected widget and those inside it that count as selected along with it from the outside in
        static std::vector<IWidget*> findSelectionChain(IWidget* selected);

        /// @brief Moves the group's selection one step in the direction. With nothing selected, or the selected widget gone, it
        ///        selects the candidate nearest the group's top left instead
        /// @return false when no candidate lies that way.
        bool moveSelection(const SelectionDirection direction);

        /// @brief Offers the direction to the containers around the selected widget the innermost first (see IWidget::stepSelectionInside)
        /// @return Whether one of them had a widget to select
        bool stepInsideContainers(IWidget* selected, const SelectionDirection direction);

        /// @brief Selects the group's next candidate: by their scenes' priority, then in reading order, rows from the top, each
        ///        from the left. The first one again after the last
        void selectNextWidget();

        /// @brief Makes the candidate the group's selected widget, and brings it into view
        void select(const SelectionCandidate& candidate);

        /// @brief Has every container around the widget bring it into view, see IWidget::bringChildIntoView
        static void bringIntoView(IWidget* widget);

        /// @brief The windows the window buttons step through, in the window list's order: shown, neither in a tab nor a popup's
        static std::vector<Window*> getSelectionStops();

        /// @brief Brings the next or previous stop after the window in front to the front, with its selection. Not while a popup is in front
        static void stepToWindow(const Window* front, const i32 step);

        /// @brief Moves the selection on into the window lying that way on the screen from the group's selected widget, past
        ///        the group's edge, as a Wii Remote's directions do
        void moveToWindowAhead(const SelectionDirection direction);

        /// @brief Brings this window to the front. Its group keeps the widget it had selected in it, else selects the candidate
        ///        of this window ahead of the point, or the one nearest its top left
        void enterWindow(const Vector2& from, const SelectionDirection direction);

        /// @brief The group's candidate ahead in the direction from the point, the one straight ahead winning over a nearer one
        ///        off to the side. One reaching past the point both ways, as a wide widget below does for Right, comes last. Only those of the given window, unless it is nullptr. nullptr when there is none
        ///        In a ScrollView the ones straight ahead in it come first for the selection to leave it at the content's end.
        ///        One scrolled out of view counts only from inside that view and one covered by a cell in front of it last of all
        const SelectionCandidate* findCandidateAhead(const Vector2& from, const SelectionDirection direction, const Window* inWindow) const;

        /// @brief Whether the group's selection can go to the candidate. It shows, or the selected widget is in the ScrollView it is scrolled out of, which then scrolls to it
        bool isWithinReach(const SelectionCandidate& candidate) const;

        /// @brief Whether the widget lies in the container. The container is only compared
        static bool isInside(const IWidget* widget, const IWidget* container);

        /// @brief The group's candidate nearest its top left, or that of the given window's candidates, unless it is nullptr. Also
        ///        nullptr when there is none
        const SelectionCandidate* findFirstCandidate(const Window* inWindow) const;

        /// @brief The group's candidate of its selected widget, nullptr when it didn't interact last frame
        const SelectionCandidate* findSelectedCandidate() const;

        /// @brief The direction as a step on the screen, y running downward. None has no length
        static Vector2 getDirectionAxis(const SelectionDirection direction);

        /// @brief How far a rectangle on the screen lies to the side of the point, along the across axis. To its nearest edge,
        ///        0 while it spans the point
        static f32 getDistanceAcross(const Vector2& from, const Vector2& min, const Vector2& max, const Vector2& across);

        /// @brief Adds a widget that interacts this frame to its docking group's candidates. Called by IWidget::Interact with its
        ///        scene, nullptr for none, and its rectangle's corners in its window's pixels, y running upward. Not for a widget under a popup
        /// @param prefab The innermost prefab around it, nullptr for none
        /// @param view How the ScrollViews around it show it
        static void addSelectionCandidate(IWidget& widget, const Scene* scene, const SelectionArea& area, const IWidget* prefab, const SelectionArea& prefabArea, const SelectionView& view);

        /// @brief Gives the only candidate of a prefab the prefab's whole area. The directions find a small one such as a LabeledCheckBox's box as easily as its caption
        static void widenLoneCandidates();

        /// @brief Whether the widget is the selected one of the group in front, or counts as selected along with it. The selection shows
        static bool isSelectionShownOn(const IWidget& widget);

        /// @brief Whether isSelectionShownOn holds for the widget or one inside it.
        static bool isSelectionShownInside(const IWidget& widget);

        /// @brief The confirm button's changes this frame for the widget (see SelectionPress)
        static SelectionPress readSelectionPress(const IWidget& widget);

        /// @brief How far the arrow keys or a controller push now for the widget (see IWidget::readSelectionMotion)
        static Vector2 readSelectionMotion(const IWidget& widget);

        /// @brief How far a controller's directional pad or left stick is pushed. Y upward and at most 1 long
        static Vector2 readControllerMotion(const PlatformBridge::Controller& controller);

        /// @brief The held arrows as one push. 1 long, also between two of them
        static Vector2 toMotion(const bool up, const bool down, const bool left, const bool right);

        /// @brief Whether the keys or a controller are in the foreground, so the pointer hovers nothing
        static bool isPointerHidden();

    //Layout and drawing
        /// @brief Takes a strip of `thickness` off the given edge of `client` and returns it,
        ///        shrinking `client` by what it took. Never takes more than is left.
        static ScreenRect reserveEdge(const DockEdge edge, const f32 thickness, ScreenRect& client);

        /// @brief Takes over the native window's size if it changed since Interact took it, then sets the viewport, every frame
        ///        since Interact usually took the change already.
        void updateProjection();

        /// @brief Everything updateProjection does but the viewport, which belongs to whichever window's frame is being drawn.
        /// @return whether the size changed.
        bool updateSize();

        /// @brief Draws the corner radii, background, root Lasagna, scenes, frame and tooltip into whatever framebuffer and viewport are set.
        void drawContent();

        /// @brief Sets what stays the same for every frame: depth test, blending, the clear color and the drawn area.
        void setUpContext();

        /// @brief Has the window's content drawn over the whole window, in the pixels of its framebuffer.
        void applyViewport();

        /// @brief Clears the last frame and sets the blending the window's content is drawn with.
        void beginFrame();

        /// @brief Draws the border over the scenes, when it has a width.
        void drawFrame();

        /// @brief Whether drawFrame draws the border. It has a width and the window isn't in a tab
        bool isFrameDrawn() const;

        /// @brief Draws the background's fill this far inside the window on each side, x left and right, y top and bottom.
        ///        UpdateLayout gives it the frame's width and the gap while there is a gap, else none
        void insetBackground(const Vector2& shrink);

        /// @brief Sizes the background to the whole window and the frame to it less the glow's margin on each side, and tells
        ///        the frame whether there is a gap for its inward glow. Called by UpdateLayout
        void placeParts(const f32 glowMargin);

        /// @brief The frame's width the layout leaves room for. None when it isn't drawn or the window fills the screen
        f32 getLaidOutFrameWidth() const;

        /// @brief How far the frame moves in so its outer glow stays inside the window. The glow's width while the frame and
        ///        its glow show, else none
        f32 getFrameGlowMargin() const;

        /// @brief Whether the frame's width or glow changed since UpdateLayout last laid the window out
        bool isFrameLayoutStale() const;

        /// @brief Draws the frame's inward glow again in the gap the cut to the background erased, while there is one
        void drawGapGlow();

        /// @brief Erases what the scenes and their lists drew outside the background's fill. In the rounded corners, and in a
        ///        gap between the fill and the frame. Before the frame, which lies outside the fill when there is a gap
        void cutToBackground();

        /// @brief Erases what lies outside the fill and the frame together, so a context menu or tooltip drawn over
        ///        everything leaves the corners clear too
        void cutToOutline();

        /// @brief Cuts to the given shapes. Not while in a tab, where the host's own picture lies around the window, and not
        ///        when a shape keeps the whole window
        void cutToShapes(std::span<const CutShape> shapes);

        /// @brief The background's fill as it is drawn now: inset, and with its corners where a transition has them
        CutShape getBackgroundCutShape() const;

        /// @brief The frame's outer edge as it is drawn now
        CutShape getFrameCutShape() const;

        /// @brief Draws the root Lasagna, when the window has one.
        void drawLasagna();

        /// @brief Has the root Lasagna's widgets do their per-frame work, when the window has one.
        void updateLasagna();

        /// @brief Hands the corner radii to the background and border, with the corners where docked windows meet squared.
        void applyCornerRadii();

        /// @brief Keeps the radii a part shows through its style layers as the ones asked for
        void takeCornerRadii(Vector4& asked, const IWidgetDecoration& part);

        /// @brief The radii with the corners where docked windows meet squared, or the tab's while the window is in a tab. None
        ///        when the window is the whole screen
        Vector4 drawnCornerRadii(const Vector4& radii) const;

        /// @brief Whether the window is the whole screen, as on Android (Surface::FillsScreen)
        bool fillsScreen() const;

        /// @brief Has the background, the border and the transitions take their values again. The flavors changed
        void restyleParts();

        /// @brief Puts the scope a popup's window lies in, for itself and its widgets. Set by IPopup before the popup's widgets are made
        void setStyleScope(const StyleScope scope);

        /// @brief Takes the transitions through the flavors again when they changed since the window last did
        void followFlavors();

        /// @brief Whether the scene draws and takes its space: it is active, and not hidden while this window is in a tab.
        bool isSceneShown(const Scene* scene) const;

    //Docking
        /// @brief The list of windows docked to the given edge.
        std::list<Window*>& dockedWindows(const DockEdge edge);
        const std::list<Window*>& dockedWindows(const DockEdge edge) const;

        /// @brief The window at the root of this window's docking group, which is this one when it is docked to nothing.
        Window* getDockRoot();

        /// @brief Whether the given window is this one's host, or the host of a window further up the chain.
        bool isDockedTo(const Window* window) const;

        /// @brief Docks a window at the given place among the ones on the edge. DockWindow appends.
        bool dockWindowAt(Window* window, const DockEdge edge, const uSize index);

        /// @brief Leaves the window this one is docked to, which then lays out the windows left on that edge.
        void leaveDockHost();

        /// @brief Lets go of every window docked to this one, where they are.
        void releaseDockedWindows();

        /// @brief Gives the window back the length it had along its host's edge before docking.
        void restoreUndockedLength();

        /// @brief Takes a window that was just minimized out of its docking group, and gives an undocked window its length back
        ///        once it is on screen again. Called from Update.
        void followMinimize();

        /// @brief Places and sizes the windows docked to this one, then the ones docked to those.
        void layoutDockedWindows();

        /// @brief Moves and resizes the window for the docking layout, and remembers where it put it.
        void setDockedGeometry(const IntVector2& position, const IntVector2& size);

        /// @brief Adds this window's edge gaps, then those of the windows docked to it and so on, to gaps
        void collectEdgeGaps(std::vector<EdgeGaps>& gaps);

        /// @brief Shares each change of a gap on this window's edges since before: this window gives up half of it on that
        ///        edge, the windows docked there the other half of their depth. The layout then places them
        void shareGapChanges(const std::array<i32, 4>& before);

        /// @brief Takes amount off the window's size on the axis across the edge. From the edge's side, so the opposite edge
        ///        stays, when keepsOpposite, else the docking layout places it afterwards. Never below _minWindowSpan
        void giveUpSpan(const DockEdge edge, const i32 amount, const bool keepsOpposite);

        /// @brief Asks the system to move and size the native window, which it does a little later, and waits for it to report
        ///        that before followDocking takes a reported geometry for a move from elsewhere. Nothing when it is there already
        void requestGeometry(const IntVector2& position, const IntVector2& size);

        /// @brief Whether the geometry requestGeometry asked for is still on its way, the reported one being older. Gives up
        ///        after _maxAwaitedFrames, so a geometry the system never grants is taken as it is. Counts one frame per call
        bool isAwaitingGeometry(const DockRect& reported);

        /// @brief Where the docking lays out from: the geometry it asked for while that is on its way, else the reported one
        DockRect getDockingRect() const;

        /// @brief Called after each draw: when the window was moved or resized since the docking layout last placed it, the
        ///        rest of its group follows.
        void followDocking();

        /// @brief Whether the window is minimized or maximized, which keeps it out of the docking layout until it is restored.
        bool isMinimizedOrMaximized() const;

        /// @brief Where the window is on screen.
        DockRect getScreenRect() const;

        /// @brief The gap on one of this window's edges, in whole pixels: the largest docking padding among this window, the windows
        ///        on that edge, and the one about to join them, if any. So the gap doesn't depend on which window hosts the other.
        i32 edgeGap(const DockEdge edge, const Window* joining) const;

        /// @brief The window's own size away from the given edge of its host: its width beside it, its height above or below.
        i32 dockDepth(const DockEdge edge) const;

        /// @brief Where a window of the given depth goes when it sits at index among count windows on one of this window's edges.
        ///        The docking layout and the docking preview both place by it, so the preview shows exactly where it lands.
        DockRect dockSlot(const DockRect& host, const DockEdge edge, const uSize index, const uSize count, const i32 depth, const i32 gap) const;

        /// @brief The corners where a docked window meets this one, clockwise from the top-left like the radii.
        std::array<bool, 4> getSquaredCorners() const;

        /// @brief Marks the two corners at the ends of an edge.
        static void squareEdgeCorners(std::array<bool, 4>& squared, const DockEdge edge);

        /// @brief The edge across from the given one.
        static DockEdge oppositeEdge(const DockEdge edge);

    //Dragging to dock
        /// @brief Called after each draw: while the window is dragged, finds where it would dock and shows the preview there.
        void updateDockSnap();

        /// @brief The closest edge of another window the dragged one is near enough to dock to, if any. A WindowTab strip under the
        ///        cursor wins over every edge.
        DockSnap findDockSnap() const;

        /// @brief The WindowTab whose strip lies under the cursor, if the dragged window may drop into it.
        DockSnap findTabSnap() const;

        /// @brief The place a window would take among the ones already on the edge: before every one whose middle lies past its own.
        uSize dockIndexFor(const DockRect& dragged, const DockEdge edge) const;

        /// @brief Shows the docking preview over the given place on the screen, rounded with the given radii, creating it the first time.
        void showDockPreview(const DockRect& slot, const Vector4& cornerRadii);

        /// @brief This window's corner radii with the corners that would meet a window it docks to on the given edge squared, the
        ///        way they will be once it is docked.
        Vector4 cornerRadiiDockedAt(const Vector4& radii, const DockEdge edge) const;

        /// @brief Hides the docking preview, if it shows: fades it out over its Opacity transition, at once without one.
        void hideDockPreview();

        /// @brief Draws the docking preview while it fades out, and hides it once it has.
        void fadeDockPreview();

        /// @brief How far the dragged window is from where it would sit docked to the host's edge, across that edge.
        static i32 dockDistance(const DockRect& dragged, const DockRect& host, const i32 gap, const DockEdge edge);

        /// @brief How far the dragged window and the host overlap along the edge. Without overlap there is nothing to dock to.
        static i32 dockOverlap(const DockRect& dragged, const DockRect& host, const DockEdge edge);

    //Popups
        /// @brief Has every popup on the stack react to the frame's input, bottom first.
        void interactPopups();

        /// @brief Has every popup on the stack do its per-frame work, bottom first.
        void updatePopups();

        /// @brief Draws every popup on the stack, bottom first, then closes the top one if it was asked to.
        void drawPopups();

        /// @brief Closes the top popup if its window was asked to close: takes it off the stack and sends its result, then fades
        ///        its window out over its Opacity transition before destroying it, at once without one or while this window is hidden.
        void closeTopPopup();

        /// @brief Draws the closed popups while their windows fade out, and destroys those that have.
        void drawFadingPopups();

        /// @brief The window of the top popup, or this window when no popup is open.
        Window* getTopPopupWindow();

        /// @brief Gives the popup's window the opening scene's Aesthetic, when the scene has one of its own
        static void takeOpenerAesthetic(const IPopup* popup, const Scene& opener);

        /// @brief Drops a request to close while a popup lies over this window.
        void refuseCloseWhileBlocked();

        /// @brief Centers this window over the given one.
        void centerOver(const Window* window);

        /// @brief Makes the given window this one's native owner, which keeps this one above it.
        void setNativeOwner(const Window* owner);

        /// @brief Gives this window a taskbar button, or takes it away, as the docking preview has none
        void showInTaskbar(const bool show);

    //Tabs
        /// @brief Docks this window into the WindowTab: it leaves its docking group, its native window hides, and from then on the
        ///        WindowTab's window draws it.
        /// @return false for popups' windows and docking previews, for the WindowTab's own window, and for a window the WindowTab
        ///         lies inside, in its own tabs or in tabs further in.
        bool enterTab(WindowTab* tab);

        /// @brief Takes this window out of its WindowTab. It gets back the size it had before, with its top-left corner at the given
        ///        place on the screen, and shows once it has drawn a frame of its own.
        void leaveTab(const IntVector2& position);

        /// @brief Where a WindowTab's content area lies, as the WindowTab hands it to its selected window
        struct TabPlacement
        {
            ScreenRect _ContentArea {}; //in the WindowTab's untilted layout, the host window's pixels, y running upward
            IntVector2 _ScreenPosition { 0 }; //the content area's top-left corner on the screen, around it while it is turned
            Vector4 _CornerRadii { 0.0f };
            Matrix4 _HostView {}; //the WindowTab's projection times the frame it draws in
            f32 _Depth { 0.0f }; //where the WindowTab lies in that layout
            bool _IsFlat { true }; //drawn through a viewport. Otherwise turned. Placed through _HostView
        };

        /// @brief Has this window's widgets react to the frame's input while it sits in a WindowTab's content area. The mouse reaches
        ///        it whenever it reaches the host window.
        void interactInHost(const TabPlacement& placement);

        /// @brief Draws this window into its WindowTab's content area, with the WindowTab's window's context current. Flat, through
        ///        a viewport and scissor box set to the content area; turned, through a frame that lays its content onto the
        ///        turned area, cut by clip planes.
        void drawInHost(const TabPlacement& placement);

        /// @brief drawInHost for a turned WindowTab: through _turnedContentFrame, cut to the area by clip planes, its depth reset
        ///        across the turned area only
        void drawTurnedInHost();

        /// @brief Keeps the hidden native window right under the content area, so the cursor reads the same as on the window
        ///        itself, lays the window out at the area's size and, while it is turned, works out the frame its content is
        ///        drawn and read through.
        /// @return the content area in whole framebuffer pixels: left, bottom, width and height. A host that is in a tab itself is
        ///         drawn into its own host's framebuffer, so the area is shifted by where the host lies there
        IntVector4 placeInHost(const TabPlacement& placement);

        /// @brief The frame that lays this window's content onto a turned content area: its projection times the frame is the
        ///        host's view of the area, x, y and w taken from the content flattened onto it, depth from the content's own,
        ///        so the content keeps its stacking while it lies flat on the area
        Matrix4 getTurnedContentFrame(const TabPlacement& placement) const;

        /// @brief Gives the turned content area a fresh depth buffer: the far depth across the area, the host's depth left as it
        ///        is around it. Shader::ClearDepth calls it while the content draws turned
        void resetTurnedContentDepth();

        /// @brief The point of this window, in its pixels with y running upward, that lies under the given point of the screen.
        ///        Turned in a tab, through the host's point
        Vector2 screenToWindowPoint(const IntVector2& screenPoint) const;

        /// @brief The point of the screen that lies over the given point of this window. Turned in a tab, through the host's point
        IntVector2 windowPointToScreen(const Vector2& windowPoint) const;

        /// @brief For a widget in a window that is turned in a tab: the cursor, read through the host's, in the window's pixels
        /// @return false for any other window, whose widgets read the cursor from its native window
        static bool readTurnedTabPointer(Surface* surface, PointerState& pointer);

        /// @brief Moves the window with the cursor, held at the given point, until the left button is let go, then ends the drag,
        ///        which docks or tabs it where its preview showed. For a window just pulled out of a tab, since the press that
        ///        drags it began in another window.
        void beginCursorDrag(const IntVector2& grabPoint);

        /// @brief Called after each draw: keeps the cursor at the grab point while the window follows it.
        void followCursor();

        /// @brief The window whose WindowTab this one is docked into, or nullptr.
        Window* getTabHostWindow() const;

        /// @brief Whether this window lies in one of the given window's tabs, directly or in tabs further in.
        bool isInTabsOf(const Window* window) const;

        /// @brief Marks this window's WindowTabs not shown, and those of the windows in them, so only the ones that interact this
        ///        frame count as shown. Called by a window that isn't in a tab, before its content interacts
        void resetShownTabs();

        /// @brief Whether the WindowTab still lives in one of the windows, so a pointer kept from an earlier frame is safe to use.
        static bool isRegisteredWindowTab(const WindowTab* tab);

    //Screens
        /// @brief Fires OnScreenChange when the window moved to another screen, or its screen turned or changed resolution.
        ///        Not for the screen it is first seen on. Called from Interact
        void followScreen();

        /// @brief Has the companion window interact, update and draw along with this one, after its popups
        void addCompanion(Window& companion);

        /// @brief Stops driving the companion window, before it is destroyed
        void removeCompanion(Window& companion);

        void interactCompanions();
        void updateCompanions();
        void drawCompanions();

        /// @brief Whether the window still exists, so its companions' owner can leave it safely during shutdown
        static bool isLiveWindow(const Window* window);

    //Layout file
        /// @brief Reads the layout file and applies it once, or creates the file if it doesn't exist yet
        static void loadLayoutOnce();

        /// @brief Puts the windows where the layout file's text tell them
        static void applyLayout(const std::string& text);

        /// @brief Returns the layout file's text for the windows as they are now.
        static std::string writeLayout();

        /// @brief Returns the sections of the layout file that aren't the windows', such as Fishtank VR's desk, which the user
        ///        may have written by hand, so writing the layout keeps them. Empty while there is no file
        static std::string readOtherSections(const std::filesystem::path& path);

        /// @brief Marks the layout changed, so it is written at the start of the next frame.
        static void markLayoutChanged();

        /// @brief Writes the layout file when it was marked changed. Once per frame, from the first window's Interact.
        static void saveLayoutIfChanged();

        /// @brief Notices a change of this window's maximized or minimized state, and of its position or size once the mouse
        ///        button is up, so a drag counts once it ends. Called from Update.
        void watchLayout();

        /// @brief Moves a window saved where no monitor shows it anymore onto the primary monitor's work area.
        static IntVector4 keepOnMonitors(const IntVector4& rect);

        /// @brief Returns the window with the given name, or nullptr.
        static Window* findWindow(std::string_view name);

        /// @brief Returns the WindowTab with the given path, or nullptr.
        static WindowTab* findWindowTab(std::string_view path);

    //Native window
        Surface* _window {nullptr};

        // The first window created. Every later one shares its textures, buffers and shaders, which are only loaded once
        static inline Surface* _shareWindow { nullptr };

        i32
            _width { 1280 },
            _height { 720 };
        std::string
            _name,
            _windowTitle { "RetroFuturaGUI Window" },
            _shownTitle { "RetroFuturaGUI Window" }; //the scenes' or its own: GetShownTitle.
        WindowRole _role { WindowRole::Normal };
        std::unique_ptr<Projection> _projection;
        std::optional<Background> _background {};
        std::optional<Border> _border {};
        std::optional<ShapeCut> _shapeCut {}; //erases what is drawn outside the rounded corners
        bool
            _showAfterDraw { false }, //a popup's window that just opened, or a window that just left a tab, and shows once it has drawn
            _isHidden { true }, //wasn't drawn last frame, or the system doesn't show it: draws without transitions
            _isDrawnSinceUpdate { false };
        TransitionValue<f32> _opacity {}; //the native window's, for a popup's or the docking preview's fades
        f32 _appliedOpacity { 1.0f }; //what the native window last got, so it is only set again on a change

    //Input
        i32
            _minWindowSpan { 100 },
            _windowPosX { 0 },
            _windowPosY { 0 };
        f64
            _prevResizeX { 0.0 },
            _prevResizeY { 0.0 },
            _cursorPosX { 0.0 },
            _cursorPosY { 0.0 },
            _absoluteCursorPosX { 0.0 },
            _absoluteCursorPosY { 0.0 },
            _boundaryThreshold { 10.0 };
        ResizeEdge _resizeEdge { ResizeEdge::None };
        bool
            _isResizing { false },
            _wasMouseButtonDown { false },
            _windowSizeChanged { false },
            _ignoreHeldPress { false }, //the window just took the mouse, and the button may still be down from the click that caused it
            _hasPointer { false }; //the mouse reaches this window: it lies on top under the cursor, or took the press that is still held
        PlatformBridge::CursorIcon
            _cursorIcon { PlatformBridge::CursorIcon::Arrow }, //the last icon handed to PlatformBridge, which shows the arrow until the first
            _requestedCursorIcon { PlatformBridge::CursorIcon::Arrow }; //what a widget under the mouse asked for this frame
        WheelParts _takenWheelParts { WheelParts::None }; //of this frame's wheel and pinch, by the widgets drawn so far
        std::vector<DroppedFiles> _droppedFiles {};
        Signal<std::vector<std::string>, Vector2>
            _onFilesDropped,
            _onFilesDroppedAsync;

    //Selection
        WidgetReference<IWidget> _selectedWidget {}; //kept by a docking group's root for the whole group
        Vector2 _selectedCenter { 0.0f }; //where the selected widget last lay on the screen, so a direction moves on from there once it stops interacting
        static inline std::vector<SelectionCandidate>
            _selectionCandidates {}, //this frame's, as the widgets interact
            _lastSelectionCandidates {}; //last frame's, which the directions choose from
        static inline std::vector<WidgetReference<IWidget>>
            _shownSelection {}, //the selected widget of the group in front and those inside it selected along with it, while the keys or a controller are in the foreground
            _confirmedWidgets {}; //the widgets that took the confirm button's press, until it is let go
        static inline InputDevice _foregroundInputDevice { InputDevice::Mouse };
        static inline u32 _foregroundControllerId { 0 };
        static inline SelectionDirection _heldControllerDirection { SelectionDirection::None };
        static inline std::chrono::steady_clock::time_point _nextControllerRepeat {};
        static inline IntVector2 _lastCursorPosition { 0 };
        static inline u32 _escapePressCountSeen { 0 }; //once per press, so a held Escape doesn't repeat Back
        static inline bool
            _wasConfirmKeyDown { false },
            _wasConfirmButtonDown { false },
            _isConfirmHeld { false }, //confirm was pressed on a selected widget and hasn't been let go yet
            _isConfirmStart { false }, //this frame's, for the selected widget
            _isConfirmRelease { false }; //this frame's, for _confirmedWidgets
        static inline Signal<>
            _onForegroundInputDeviceChanged,
            _onForegroundInputDeviceChangedAsync;
        static constexpr f32
            _stickDeadZone { 0.5f },
            _motionDeadZone { 0.2f }; //smaller, so a slight push moves slowly
        static constexpr std::chrono::milliseconds
            _controllerRepeatDelay { 400 },
            _controllerRepeatInterval { 100 };

    //Layout and drawing
        Lasagna* _lasagna { nullptr };

        // scenes - borrowed, owned by whoever loaded them
        std::vector<Scene*> _scenes {};
        ScreenRect _clientRect {};
        IntVector2 _lastSize = { _width, _height };
        Vector4
            _backgroundCornerRadii { 0.0f }, //the radii asked for, before docking squares any corner
            _borderCornerRadii { 0.0f },
            _appliedBackgroundCornerRadii { -1.0f }, //what the background and border last got, so they are only set again on a change
            _appliedBorderCornerRadii { -1.0f };
        TransitionSettings
            _transitionSettings {}, //read by the background and border
            _ownTransitions {};
        std::vector<std::string> _flavorNames {};
        std::vector<u32> _flavorHashes {}; //its scope's entries for windows, then the same flavors, as the StylingManager keeps them. The background and border read these
        StyleScope _styleScope { StyleScope::None }; //a popup's window lies in its popup type's scope, and so do the widgets in it
        std::string _aesthetic {};
        u32 _styleGeneration { 0 }; //the StylingManager's generation the transitions were last taken at

    //Docking
        std::list<Window*>
            _bottomDockedWindows {},
            _rightDockedWindows {},
            _topDockedWindows {},
            _leftDockedWindows {};
        f32
            _dockingPadding { 0.0f },
            _borderGap { 0.0f };
        Vector2 _laidOutFrame { -1.0f }; //the glow's margin and the frame's width UpdateLayout last laid out for
        static inline bool _noCornerRadiiWhenDocked { true };
        Window* _dockHost { nullptr };
        DockEdge _dockHostEdge { DockEdge::Top };
        i32 _undockedLength { 0 }; //length before docking for restore when undocking
        IntVector2 //Where the docking layout last saw or put the window, so a move or resize from anywhere else stands out
            _dockedPosition { 0 },
            _dockedSize { 0 };
        IntVector2 //What requestGeometry last asked the system for. Until it reports it, it still reports where the window was
            _awaitedPosition { 0 },
            _awaitedSize { 0 };
        u32 _awaitedFrames { 0 }; //how many more frames the docking waits for it, 0 when it awaits nothing
        static constexpr u32 _maxAwaitedFrames { 30 };
        bool _dockingLayoutPending { false }; //The layout had to skip this window while it was minimized or maximized, so it lays out its group once it is restored
        bool
            _isUndockedLengthPending { false },
            _wasMinimizedInGroup { false };

    //Dragging to dock
        bool _isDragged { false };
        IntVector2 _dragStartPosition { 0 };
        DockSnap _dockSnap {};
        static constexpr i32 _snapDistance { 32 };
        std::unique_ptr<Window> _dockPreview { nullptr }; //created the first time this window is dragged near an edge

    //Popups
        std::vector<std::unique_ptr<IPopup>> _popups {};
        std::vector<std::unique_ptr<IPopup>> _fadingPopups {}; //closed, off the stack, kept until their windows have faded out
        Window* _popupHost { nullptr }; //set on popups' windows only: the window holding the popup stack

    //Tabs
        WindowTab* _tabHost { nullptr }; //the WindowTab this window is docked into/which window draws it
        std::vector<WindowTab*> _windowTabs {}; //the WindowTabs in this window's scenes, registered by them
        IntVector2
            _untabbedSize { 0 },
            _cursorGrabPoint { 0 }; //where the cursor holds the window while it follows the cursor after being pulled out of a tab
        Vector4 _tabCornerRadii { 0.0f }; //the content area's radii, which the window takes while it is in a tab
        IntVector2 _hostFramebufferOrigin { 0 }; //where its content area lies in the framebuffer it is drawn into while in a tab
        Matrix4 _turnedContentFrame {}; //the frame its content is drawn and read through while it is turned in a tab.
        std::unique_ptr<Plane> _turnedDepthReset { nullptr }; //the content area, drawn into the depth buffer only, made when first turned.
        bool
            _followsCursor { false }, //whether window should move when pulled out off a tab
            _isTurnedInTab { false }; //whether its WindowTab is turned, so it is drawn through _turnedContentFrame

    //Screens
        std::string _screenName {}; //the screen it was last seen on.
        IntVector2 _screenResolution { 0 };
        ScreenOrientation _screenOrientation { ScreenOrientation::Landscape };
        bool _isScreenSeen { false };
        Signal<>
            _onScreenChange,
            _onScreenChangeAsync;
        std::vector<Window*> _companions {}; //driven by this window, owned by whoever asked for them

    //Layout file
        static inline std::string _layoutFile { "RetroFuturaGUI.ini" };
        static constexpr i32
            _grabStripHeight { 32 }, //how much of a saved window's top must lie on a monitor to be grabbed there by its bar
            _grabStripMinimumWidth { 64 };
        static inline bool
            _isLayoutLoaded { false },
            _isLayoutChanged { false };
        IntVector2
            _normalPosition { 0 },
            _normalSize { 0 };
        bool
            _wasMaximized { false },
            _wasMinimized { false },
            _wasCloseRequested { false }; //the layout is written once when the window is asked to close

        friend class ControllerTyping; //reads the right stick as the selection reads the left one
        friend class IPopup; //creates its window through the private constructor and puts its scope
        friend class WindowTab; //registers itself, docks windows into itself and draws the selected one
        friend class IWidget; //reads the cursor through the host while its window is turned in a tab
        friend class Scene; //tells the window when its title changes
#if RETROFUTURAGUI_FISHTANK_VR
        friend class FishtankScreen; //creates a companion window through the private constructor and has this one drive it
        friend class ScreenBadge; //likewise, a small one showing which screen is which
#endif

        /// @brief Works out the title shown again, and when it changed, hands it to the native title bar and every scene.
        /// @return Whether it changed.
        bool followSceneTitles();
    };
}