/* What a Window draws into and reads the system's input from: one native window and its GL context on the desktop
   (MultiWindow/Surface.cpp, through GLFW), the one screen on Android (SingleScreen/Surface.cpp, through EGL).

   Everything that differs between the two lives behind this class, so the rest of the library never names GLFW, EGL or a
   native window handle. A widget keeps the Surface of the window it lies in, as it kept the GLFW window before.
*/
#pragma once
#include "config.hpp"
#include "CursorIcon.hpp"
#include "DragDrop.hpp"
#include <memory>
#include <string_view>

namespace RetroFuturaGUI
{
    /// @brief How a new Surface starts out
    struct SurfaceSettings
    {
        i32
            _Width { 1280 },
            _Height { 720 };
        std::string_view _Title {};
        bool
            _IsVisible { true }, //shown at once; a popup's and the docking preview's show once they are placed
            _IsFloating { false }, //stays above the other windows, as the docking preview does
            _TakesFocusOnShow { true };
    };

    class Surface final
    {
    public:
        /// @brief Files dropped on the surface: their UTF-8 paths, as the system handed them over
        using DropCallback = void(*)(Surface* surface, const i32 pathCount, const char* paths[]);

        /// @brief Starts the windowing system. Once per process, before the first Surface
        /// @return false when it couldn't start
        static bool InitPlatform();

        /// @brief Ends the windowing system, after the last Surface is gone
        static void TerminatePlatform();

        /// @brief Creates a surface with its GL context, sharing textures, buffers and shaders with the given one. The first
        ///        one created also loads the GL functions
        /// @return nullptr when it couldn't be created
        static Surface* Create(const SurfaceSettings& settings, Surface* share);

        /// @brief Destroys the surface and its GL context. Nothing happens for nullptr
        static void Destroy(Surface* surface);

        /// @brief Makes the surface's GL context current on this thread. nullptr leaves none current
        static void MakeCurrent(Surface* surface);

        /// @brief The surface whose GL context is current on this thread, or nullptr
        static Surface* GetCurrent();

        /// @brief Hands the system's pending events to the surfaces. input, resizes, closing, dropped files
        static void PollEvents();

        /// @brief Ends the frame, once every window has drawn. On Android it shows the screen's frame then, with the popups drawn
        ///        over it (see IsOverlay). On the desktop each surface showed its own as it swapped
        static void EndFrame();

        Surface(const Surface&) = delete;
        Surface(Surface&&) = delete;
        auto operator =(const Surface&) = delete;
        auto operator =(Surface&&) = delete;
        ~Surface();

    //Frame
        /// @brief Shows what was drawn since the last swap. On Android the screen's frame shows at EndFrame
        void SwapBuffers();

        /// @brief Whether the surface draws over another's picture rather than into a picture of its own: a popup's on Android,
        ///        which shares the one screen with the window under it. Its window then leaves the colors as they are when it
        ///        starts a frame, and clears the depth only
        bool IsOverlay() const;

        /// @brief Whether the surface is the whole screen, as every one is on Android. No corners or bar of its own, the device's
        ///        status bar over its top
        bool FillsScreen() const;

        /// @brief Whether the user or the program asked the surface to close
        bool ShouldClose() const;
        void SetShouldClose(const bool shouldClose);

    //Place and state
        /// @brief Where the surface's top-left corner lies on the screen, y running downward
        void GetPosition(i32& x, i32& y) const;
        void SetPosition(const i32 x, const i32 y);

        /// @brief The surface's size in the layout's pixels, which the content scale turns into the framebuffer's
        void GetSize(i32& width, i32& height) const;
        void SetSize(const i32 width, const i32 height);

        /// @brief The size of what GL draws into, in its own pixels: the size times the content scale
        void GetFramebufferSize(i32& width, i32& height) const;

        /// @brief How many framebuffer pixels one pixel of the layout takes: the screen's density on Android (its dpi over 160),
        ///        so a layout and its text keep their size on a phone's dense screen. 1 on the desktop so far
        f32 GetContentScale() const;

        /// @brief The current surface's content scale, 1 without one
        static f32 GetCurrentContentScale();

        void Show();
        void Hide();
        void Minimize();
        void Maximize();
        void Restore();

        /// @brief Brings the window to the front and gives it the keyboard focus. On the one screen it does nothing
        void Focus();

        bool IsVisible() const;
        bool IsMinimized() const;
        bool IsMaximized() const;
        bool IsFocused() const;

        /// @brief The title the taskbar and the window switcher show
        void SetTitle(std::string_view title);

        /// @brief The whole surface's opacity, for fades
        void SetOpacity(const f32 opacity);

        /// @brief Lets the mouse pass through to whatever lies under the surface, as a closing popup does while it fades out
        void SetMousePassthrough(const bool passthrough);

    //Owner
        /// @brief The object that drives the surface, a Window. nullptr until one is set
        void SetUserPointer(void* pointer);
        void* GetUserPointer() const;

        /// @brief Has files dropped from other programs go to the callback
        void SetDropCallback(DropCallback callback);

    //The system's side
        /// @brief Where the cursor lies over the surface, in its coordinates
        /// @return false when the system can't tell
        bool GetMousePosition(i32& x, i32& y) const;

        /// @brief Whether the surface is the topmost one under the cursor, of any application's
        bool IsUnderMouse() const;

        /// @brief Shows the icon for the cursor while it lies over the surface
        void SetCursorIcon(const PlatformBridge::CursorIcon icon);

        /// @brief Has key presses and typed text arrive at this surface
        void TakeKeyboardInput() const;

        /// @brief The system's own number for the surface, to compare with the one input arrives at
        u64 GetNativeId() const;

        /// @brief Gives the surface a taskbar button, or takes it away
        void ShowInTaskbar(const bool show);

        /// @brief Keeps this surface above the owner, as a dialog stays above its window
        void SetOwner(const Surface* owner);

        /// @brief Takes files dragged over from other programs, as the FileExplorer does, before the drop callback sees them
        /// @return false where the system doesn't support it
        bool RegisterDropTarget(PlatformBridge::DragDrop::DropTargetEvents events);
        void RevokeDropTarget();

    private:
        Surface();

        /// @brief The windowing system's own objects, defined by MultiWindow/Surface.cpp or SingleScreen/Surface.cpp
        struct Native;
        std::unique_ptr<Native> _native;
        void* _userPointer { nullptr };
        DropCallback _dropCallback { nullptr };

        friend struct SurfaceAccess; //the windowing system's callbacks, in the same .cpp, reach a surface's own objects through it
    };
}