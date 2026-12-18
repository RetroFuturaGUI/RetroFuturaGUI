/* The desktop's Surface: one native window and its GL context each, through GLFW, with the native handles PlatformBridge
needs taken from GLFW here and nowhere else */
#include "Surface.hpp"
#include "GlApi.hpp"
#include "Input.hpp"
#include "Cursor.hpp"
#include "NativeWindow.hpp"
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include "GlfwNative.hpp"
#include <print>
#include <string>

struct RetroFuturaGUI::Surface::Native
{
    GLFWwindow* _Window { nullptr };
};

namespace RetroFuturaGUI
{
    struct SurfaceAccess
    {
        static GLFWwindow* WindowOf(const Surface* surface)
        {
            if(!surface)
                return nullptr;

            if(!surface->_native)
                return nullptr;

            return surface->_native->_Window;
        }

        static void SetWindow(Surface* surface, GLFWwindow* window)
        {
            if(!surface)
                return;

            if(!surface->_native)
                return;

            surface->_native->_Window = window;
        }

        static Surface* SurfaceOf(GLFWwindow* window)
        {
            if(!window)
                return nullptr;

            return static_cast<Surface*>(glfwGetWindowUserPointer(window));
        }

        static void OnDrop(GLFWwindow* window, const int pathCount, const char* paths[])
        {
            Surface* surface { SurfaceOf(window) };

            if(!surface)
                return;

            if(!surface->_dropCallback)
                return;

            surface->_dropCallback(surface, pathCount, paths);
        }
    };
}

bool RetroFuturaGUI::Surface::InitPlatform()
{
#if defined(TARGET_PLATFORM_LINUX)
    // PlatformBridge's Linux side speaks X11 (glfwGetX11Window, glfwGetX11Display). GLFW 3.4 would take Wayland in a
    // Wayland session, where those return nothing, so X11 is asked for: XWayland runs it there
    glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_X11);
#endif

    return GLFW_TRUE == glfwInit();
}

void RetroFuturaGUI::Surface::TerminatePlatform()
{
    glfwTerminate();
}

RetroFuturaGUI::Surface* RetroFuturaGUI::Surface::Create(const SurfaceSettings& settings, Surface* share)
{
    //Hints outlive the window they were set for, so every one this window depends on is set each time
    glfwWindowHint(GLFW_DECORATED, GLFW_FALSE);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);

    //enable transparency on cut out corners
    glfwWindowHint(GLFW_TRANSPARENT_FRAMEBUFFER, GLFW_TRUE);
    glfwWindowHint(GLFW_ALPHA_BITS, 8);

    glfwWindowHint(GLFW_VISIBLE, settings._IsVisible ? GLFW_TRUE : GLFW_FALSE);
    glfwWindowHint(GLFW_FLOATING, settings._IsFloating ? GLFW_TRUE : GLFW_FALSE);
    glfwWindowHint(GLFW_FOCUS_ON_SHOW, settings._TakesFocusOnShow ? GLFW_TRUE : GLFW_FALSE);

    //Shares GL objects with the given window, so shaders, fonts and images loaded once work in every window
    const std::string title { settings._Title };
    GLFWwindow* window { glfwCreateWindow(settings._Width, settings._Height, title.c_str(), nullptr, SurfaceAccess::WindowOf(share)) };

    if(!window)
    {
        std::println("Failed to create a GLFW window");
        return nullptr;
    }

    glfwSetWindowTitle(window, title.c_str());

    Surface* surface { new Surface() };
    SurfaceAccess::SetWindow(surface, window);
    glfwSetWindowUserPointer(window, surface);
    glfwSetDropCallback(window, &SurfaceAccess::OnDrop);
    glfwMakeContextCurrent(window);

    //The GL functions are the same for every context of the share group, so they are loaded once, with the first
    static bool isGlLoaded { false };

    if(isGlLoaded)
        return surface;

    if(0 == gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)))
    {
        std::println("Failed to load the GL functions through glad");
        Destroy(surface);
        return nullptr;
    }

    isGlLoaded = true;
    return surface;
}

void RetroFuturaGUI::Surface::Destroy(Surface* surface)
{
    if(!surface)
        return;

    delete surface;
}

RetroFuturaGUI::Surface::Surface()
: _native(std::make_unique<Native>())
{
}

RetroFuturaGUI::Surface::~Surface()
{
    GLFWwindow* window { SurfaceAccess::WindowOf(this) };

    if(!window)
        return;

    glfwDestroyWindow(window);
}

void RetroFuturaGUI::Surface::MakeCurrent(Surface* surface)
{
    glfwMakeContextCurrent(SurfaceAccess::WindowOf(surface));
}

RetroFuturaGUI::Surface* RetroFuturaGUI::Surface::GetCurrent()
{
    return SurfaceAccess::SurfaceOf(glfwGetCurrentContext());
}

void RetroFuturaGUI::Surface::PollEvents()
{
    glfwPollEvents();
}

void RetroFuturaGUI::Surface::EndFrame()
{
    //Every window showed its frame as it swapped
}

bool RetroFuturaGUI::Surface::IsOverlay() const
{
    return false;
}

bool RetroFuturaGUI::Surface::FillsScreen() const
{
    return false;
}

void RetroFuturaGUI::Surface::SwapBuffers()
{
    GLFWwindow* window { SurfaceAccess::WindowOf(this) };

    if(!window)
        return;

    glfwSwapBuffers(window);
}

bool RetroFuturaGUI::Surface::ShouldClose() const
{
    GLFWwindow* window { SurfaceAccess::WindowOf(this) };

    if(!window)
        return false;

    return GLFW_TRUE == glfwWindowShouldClose(window);
}

void RetroFuturaGUI::Surface::SetShouldClose(const bool shouldClose)
{
    GLFWwindow* window { SurfaceAccess::WindowOf(this) };

    if(!window)
        return;

    glfwSetWindowShouldClose(window, shouldClose ? GLFW_TRUE : GLFW_FALSE);
}

void RetroFuturaGUI::Surface::GetPosition(i32& x, i32& y) const
{
    GLFWwindow* window { SurfaceAccess::WindowOf(this) };

    if(!window)
        return;

    glfwGetWindowPos(window, &x, &y);
}

void RetroFuturaGUI::Surface::SetPosition(const i32 x, const i32 y)
{
    GLFWwindow* window { SurfaceAccess::WindowOf(this) };

    if(!window)
        return;

    glfwSetWindowPos(window, x, y);
}

void RetroFuturaGUI::Surface::GetSize(i32& width, i32& height) const
{
    GLFWwindow* window { SurfaceAccess::WindowOf(this) };

    if(!window)
        return;

    glfwGetWindowSize(window, &width, &height);
}

void RetroFuturaGUI::Surface::SetSize(const i32 width, const i32 height)
{
    GLFWwindow* window { SurfaceAccess::WindowOf(this) };

    if(!window)
        return;

    glfwSetWindowSize(window, width, height);
}

void RetroFuturaGUI::Surface::GetFramebufferSize(i32& width, i32& height) const
{
    //At a content scale of 1 the framebuffer has the window's own size
    GetSize(width, height);
}

f32 RetroFuturaGUI::Surface::GetContentScale() const
{
    return 1.0f;
}

f32 RetroFuturaGUI::Surface::GetCurrentContentScale()
{
    const Surface* current { GetCurrent() };

    if(!current)
        return 1.0f;

    return current->GetContentScale();
}

void RetroFuturaGUI::Surface::Show()
{
    GLFWwindow* window { SurfaceAccess::WindowOf(this) };

    if(!window)
        return;

    glfwShowWindow(window);
}

void RetroFuturaGUI::Surface::Focus()
{
    GLFWwindow* window { SurfaceAccess::WindowOf(this) };

    if(!window)
        return;

    glfwFocusWindow(window);
}

void RetroFuturaGUI::Surface::Hide()
{
    GLFWwindow* window { SurfaceAccess::WindowOf(this) };

    if(!window)
        return;

    glfwHideWindow(window);
}

void RetroFuturaGUI::Surface::Minimize()
{
    GLFWwindow* window { SurfaceAccess::WindowOf(this) };

    if(!window)
        return;

    glfwIconifyWindow(window);
}

void RetroFuturaGUI::Surface::Maximize()
{
    GLFWwindow* window { SurfaceAccess::WindowOf(this) };

    if(!window)
        return;

    glfwMaximizeWindow(window);
}

void RetroFuturaGUI::Surface::Restore()
{
    GLFWwindow* window { SurfaceAccess::WindowOf(this) };

    if(!window)
        return;

    glfwRestoreWindow(window);
}

bool RetroFuturaGUI::Surface::IsVisible() const
{
    GLFWwindow* window { SurfaceAccess::WindowOf(this) };

    if(!window)
        return false;

    return GLFW_TRUE == glfwGetWindowAttrib(window, GLFW_VISIBLE);
}

bool RetroFuturaGUI::Surface::IsMinimized() const
{
    GLFWwindow* window { SurfaceAccess::WindowOf(this) };

    if(!window)
        return false;

    return GLFW_TRUE == glfwGetWindowAttrib(window, GLFW_ICONIFIED);
}

bool RetroFuturaGUI::Surface::IsMaximized() const
{
    GLFWwindow* window { SurfaceAccess::WindowOf(this) };

    if(!window)
        return false;

    return GLFW_TRUE == glfwGetWindowAttrib(window, GLFW_MAXIMIZED);
}

bool RetroFuturaGUI::Surface::IsFocused() const
{
    GLFWwindow* window { SurfaceAccess::WindowOf(this) };

    if(!window)
        return false;

    return GLFW_TRUE == glfwGetWindowAttrib(window, GLFW_FOCUSED);
}

void RetroFuturaGUI::Surface::SetTitle(std::string_view title)
{
    GLFWwindow* window { SurfaceAccess::WindowOf(this) };

    if(!window)
        return;

    const std::string terminated { title };
    glfwSetWindowTitle(window, terminated.c_str());
}

void RetroFuturaGUI::Surface::SetOpacity(const f32 opacity)
{
    GLFWwindow* window { SurfaceAccess::WindowOf(this) };

    if(!window)
        return;

    glfwSetWindowOpacity(window, opacity);
}

void RetroFuturaGUI::Surface::SetMousePassthrough(const bool passthrough)
{
    GLFWwindow* window { SurfaceAccess::WindowOf(this) };

    if(!window)
        return;

    glfwSetWindowAttrib(window, GLFW_MOUSE_PASSTHROUGH, passthrough ? GLFW_TRUE : GLFW_FALSE);
}

void RetroFuturaGUI::Surface::SetUserPointer(void* pointer)
{
    _userPointer = pointer;
}

void* RetroFuturaGUI::Surface::GetUserPointer() const
{
    return _userPointer;
}

void RetroFuturaGUI::Surface::SetDropCallback(DropCallback callback)
{
    _dropCallback = callback;
}

bool RetroFuturaGUI::Surface::GetMousePosition(i32& x, i32& y) const
{
    GLFWwindow* window { SurfaceAccess::WindowOf(this) };

    if(!window)
        return false;

#if defined(TARGET_PLATFORM_LINUX)
    return PlatformBridge::Input::GetMouseWindowPosition(glfwGetX11Window(window), x, y);
#elif defined(TARGET_PLATFORM_WINDOWS)
    return PlatformBridge::Input::GetMouseWindowPosition(glfwGetWin32Window(window), x, y);
#else
    return false;
#endif
}

bool RetroFuturaGUI::Surface::IsUnderMouse() const
{
    GLFWwindow* window { SurfaceAccess::WindowOf(this) };

    if(!window)
        return false;

#if defined(TARGET_PLATFORM_LINUX)
    return PlatformBridge::Input::IsWindowUnderMouse(glfwGetX11Window(window));
#elif defined(TARGET_PLATFORM_WINDOWS)
    return PlatformBridge::Input::IsWindowUnderMouse(glfwGetWin32Window(window));
#else
    return true;
#endif
}

void RetroFuturaGUI::Surface::SetCursorIcon(const PlatformBridge::CursorIcon icon)
{
    GLFWwindow* window { SurfaceAccess::WindowOf(this) };

    if(!window)
        return;

#if defined(TARGET_PLATFORM_LINUX)
    PlatformBridge::Cursor::SetIcon(glfwGetX11Display(), glfwGetX11Window(window), icon);
#elif defined(TARGET_PLATFORM_WINDOWS)
    PlatformBridge::Cursor::SetIcon(glfwGetWin32Window(window), icon);
#endif
}

void RetroFuturaGUI::Surface::TakeKeyboardInput() const
{
    GLFWwindow* window { SurfaceAccess::WindowOf(this) };

    if(!window)
        return;

#if defined(TARGET_PLATFORM_LINUX)
    PlatformBridge::Input::SetActiveDisplay(glfwGetX11Display());
    PlatformBridge::Input::SetActiveWindow(glfwGetX11Window(window));
#elif defined(TARGET_PLATFORM_WINDOWS)
    PlatformBridge::Input::SetActiveWindow(glfwGetWin32Window(window));
#endif
}

u64 RetroFuturaGUI::Surface::GetNativeId() const
{
    GLFWwindow* window { SurfaceAccess::WindowOf(this) };

    if(!window)
        return 0;

#if defined(TARGET_PLATFORM_LINUX)
    return static_cast<u64>(glfwGetX11Window(window));
#elif defined(TARGET_PLATFORM_WINDOWS)
    return reinterpret_cast<u64>(glfwGetWin32Window(window));
#else
    return 0;
#endif
}

void RetroFuturaGUI::Surface::ShowInTaskbar(const bool show)
{
    GLFWwindow* window { SurfaceAccess::WindowOf(this) };

    if(!window)
        return;

#if defined(TARGET_PLATFORM_LINUX)
    PlatformBridge::NativeWindow::ShowInTaskbar(glfwGetX11Display(), glfwGetX11Window(window), show);
#elif defined(TARGET_PLATFORM_WINDOWS)
    PlatformBridge::NativeWindow::ShowInTaskbar(glfwGetWin32Window(window), show);
#endif
}

void RetroFuturaGUI::Surface::SetOwner(const Surface* owner)
{
    GLFWwindow* window { SurfaceAccess::WindowOf(this) };

    if(!window)
        return;

    GLFWwindow* ownerWindow { SurfaceAccess::WindowOf(owner) };

    if(!ownerWindow)
        return;

#if defined(TARGET_PLATFORM_LINUX)
    PlatformBridge::NativeWindow::SetOwner(glfwGetX11Display(), glfwGetX11Window(window), glfwGetX11Window(ownerWindow));
#elif defined(TARGET_PLATFORM_WINDOWS)
    PlatformBridge::NativeWindow::SetOwner(glfwGetWin32Window(window), glfwGetWin32Window(ownerWindow));
#endif
}

bool RetroFuturaGUI::Surface::RegisterDropTarget(PlatformBridge::DragDrop::DropTargetEvents events)
{
    GLFWwindow* window { SurfaceAccess::WindowOf(this) };

    if(!window)
        return false;

#if defined(TARGET_PLATFORM_WINDOWS)
    return PlatformBridge::DragDrop::RegisterDropTarget(glfwGetWin32Window(window), std::move(events));
#elif defined(TARGET_PLATFORM_LINUX)
    return PlatformBridge::DragDrop::RegisterDropTarget(reinterpret_cast<void*>(glfwGetX11Window(window)), std::move(events));
#else
    return false;
#endif
}

void RetroFuturaGUI::Surface::RevokeDropTarget()
{
    GLFWwindow* window { SurfaceAccess::WindowOf(this) };

    if(!window)
        return;

#if defined(TARGET_PLATFORM_WINDOWS)
    PlatformBridge::DragDrop::RevokeDropTarget(glfwGetWin32Window(window));
#elif defined(TARGET_PLATFORM_LINUX)
    PlatformBridge::DragDrop::RevokeDropTarget(reinterpret_cast<void*>(glfwGetX11Window(window)));
#endif
}