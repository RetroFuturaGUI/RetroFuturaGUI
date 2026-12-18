// Android's Surface: the app has one screen and one EGL context. The first Surface is the screen; any later one (a popup's,
// say) shares the screen and the context and shows nothing of its own yet.
//
// Android takes the screen's window away whenever the app goes to the background and hands a new one over when it comes back.
// Only the EGL window surface goes with it. The context stays, current on a tiny pbuffer meanwhile, so every texture, buffer
// and shader survives, and the frames just skip drawing until the window is back
#include "Surface.hpp"
#include "AndroidApp.hpp"
#include "Controllers.hpp"
#include "GlApi.hpp"
#include "Input.hpp"
#include "Monitors.hpp"
#include <EGL/egl.h>
#include <android/log.h>
#include <android/native_window.h>
#include <cmath>
#include <format>
#include <string>

struct RetroFuturaGUI::Surface::Native
{
    bool
        _IsScreen { false },
        _IsVisible { true },
        _ShouldClose { false };
};

namespace
{
    android_app* androidApp { nullptr };

    EGLDisplay eglDisplay { EGL_NO_DISPLAY };
    EGLConfig eglConfig { nullptr };
    EGLContext eglContext { EGL_NO_CONTEXT };
    EGLSurface
        eglWindowSurface { EGL_NO_SURFACE }, //while Android lends the app a window
        eglIdleSurface { EGL_NO_SURFACE }; //1 x 1, keeps the context current without a window

    RetroFuturaGUI::Surface
        * screenSurface { nullptr },
        * currentSurface { nullptr };

    f32 contentScale { 1.0f }; //the screen's density over 160 dpi, Android's own unit for a layout's pixels
    bool isSwapPending { false }; //the screen's window has drawn its frame, which shows at EndFrame, after the popups over it

    template<typename... Args>
    void log(const android_LogPriority priority, std::format_string<Args...> format, Args&&... args)
    {
        const std::string text { std::format(format, std::forward<Args>(args)...) };
        __android_log_write(priority, "RetroFuturaGUI", text.c_str());
    }

    /// @brief Makes the context current on the window, or on the idle pbuffer while there is none
    void bindContext()
    {
        if(EGL_NO_CONTEXT == eglContext)
            return;

        const EGLSurface target { EGL_NO_SURFACE != eglWindowSurface ? eglWindowSurface : eglIdleSurface };

        if(EGL_FALSE == eglMakeCurrent(eglDisplay, target, target, eglContext))
            log(ANDROID_LOG_ERROR, "eglMakeCurrent failed: 0x{:x}", eglGetError());
    }

    void createWindowSurface(ANativeWindow* window)
    {
        if(!window)
            return;

        if(EGL_NO_SURFACE != eglWindowSurface)
            return;

        EGLint format { 0 };
        eglGetConfigAttrib(eglDisplay, eglConfig, EGL_NATIVE_VISUAL_ID, &format);
        ANativeWindow_setBuffersGeometry(window, 0, 0, format);
        eglWindowSurface = eglCreateWindowSurface(eglDisplay, eglConfig, window, nullptr);

        if(EGL_NO_SURFACE == eglWindowSurface)
        {
            log(ANDROID_LOG_ERROR, "eglCreateWindowSurface failed: 0x{:x}", eglGetError());
            return;
        }

        bindContext();
        log(ANDROID_LOG_INFO, "Window {} x {}", ANativeWindow_getWidth(window), ANativeWindow_getHeight(window));
    }

    void destroyWindowSurface()
    {
        if(EGL_NO_SURFACE == eglWindowSurface)
            return;

        const EGLSurface windowSurface { eglWindowSurface };
        eglWindowSurface = EGL_NO_SURFACE;
        bindContext(); //onto the idle pbuffer, so the context and what it holds stay
        eglDestroySurface(eglDisplay, windowSurface);
    }

    /// @brief Tells PlatformBridge the screen's size and density, which it can't ask Android for itself
    void announceScreen()
    {
        if(!androidApp)
            return;

        if(!androidApp->window)
            return;

        const i32
            width { ANativeWindow_getWidth(androidApp->window) },
            height { ANativeWindow_getHeight(androidApp->window) };
        const i32 density { androidApp->config ? AConfiguration_getDensity(androidApp->config) : ACONFIGURATION_DENSITY_MEDIUM };
        const bool isKnown { 0 < density && ACONFIGURATION_DENSITY_ANY != density && ACONFIGURATION_DENSITY_NONE != density };
        contentScale = static_cast<f32>(isKnown ? density : ACONFIGURATION_DENSITY_MEDIUM) / static_cast<f32>(ACONFIGURATION_DENSITY_MEDIUM);
        PlatformBridge::Monitors::SetScreen(static_cast<i32>(std::lround(width / contentScale)), static_cast<i32>(std::lround(height / contentScale)), contentScale);
        log(ANDROID_LOG_INFO, "Screen {} x {} pixels at a content scale of {}", width, height, contentScale);
    }

    /// @brief Whether Android handles the key itself, for every app alike: Back, the volume and the media keys, power and the
    ///        camera. The app leaves them to it
    bool isSystemKey(const int32_t key)
    {
        switch(key)
        {
            case AKEYCODE_BACK:
            case AKEYCODE_VOLUME_UP:
            case AKEYCODE_VOLUME_DOWN:
            case AKEYCODE_VOLUME_MUTE:
            case AKEYCODE_MUTE:
            case AKEYCODE_POWER:
            case AKEYCODE_CAMERA:
            case AKEYCODE_HOME:
            case AKEYCODE_APP_SWITCH:
            case AKEYCODE_MEDIA_PLAY_PAUSE:
            case AKEYCODE_MEDIA_PLAY:
            case AKEYCODE_MEDIA_PAUSE:
            case AKEYCODE_MEDIA_STOP:
            case AKEYCODE_MEDIA_NEXT:
            case AKEYCODE_MEDIA_PREVIOUS:
            case AKEYCODE_HEADSETHOOK:
                return true;
            default:
                return false;
        }
    }

    /// @brief Has the glue handle one event it took from the looper
    void processSource(android_poll_source* source)
    {
        if(!source)
            return;

        source->process(androidApp, source);
    }

    /// @brief Hands the glue's pending events to the callbacks, waiting for the next one when asked to
    void pumpEvents(const bool wait)
    {
        if(!androidApp)
            return;

        android_poll_source* source { nullptr };
        int events { 0 };

        while(0 <= ALooper_pollOnce(wait ? -1 : 0, nullptr, &events, reinterpret_cast<void**>(&source)))
        {
            processSource(source);
            source = nullptr;

            if(androidApp->destroyRequested)
                return;

            //Waiting ends with the first event; whatever else is pending goes without waiting
            if(wait)
                return;
        }
    }
}

namespace RetroFuturaGUI
{
    struct SurfaceAccess
    {
        static Surface::Native* NativeOf(const Surface* surface)
        {
            if(!surface)
                return nullptr;

            return surface->_native.get();
        }
    };
}

android_app* RetroFuturaGUI::AndroidApp::Get()
{
    return androidApp;
}

void RetroFuturaGUI::AndroidApp::Set(android_app* app)
{
    androidApp = app;
}

void RetroFuturaGUI::AndroidApp::HandleCommand(android_app* app, const int32_t command)
{
    if(!app)
        return;

    switch(command)
    {
        case APP_CMD_INIT_WINDOW:
            createWindowSurface(app->window);
            announceScreen();
        break;
        case APP_CMD_TERM_WINDOW:
            destroyWindowSurface();
        break;
        case APP_CMD_WINDOW_RESIZED:
        case APP_CMD_CONFIG_CHANGED:
            announceScreen();
        break;
        default:
        break;
    }
}

int32_t RetroFuturaGUI::AndroidApp::HandleInput(android_app* app, AInputEvent* event)
{
    if(!app)
        return 0;

    if(!event)
        return 0;

    //A controller's buttons and sticks, which would otherwise read as keys and touches
    if(PlatformBridge::Controllers::PushEvent(event))
        return 1;

    if(AINPUT_EVENT_TYPE_KEY == AInputEvent_getType(event))
    {
        const int32_t key { AKeyEvent_getKeyCode(event) };

        //Back leaves the app, and the volume keys set the volume, as everywhere else on Android
        if(isSystemKey(key))
            return 0;

        PlatformBridge::Input::PushKey(static_cast<uint32_t>(key), AKEY_EVENT_ACTION_UP != AKeyEvent_getAction(event), {});
        return 1;
    }

    if(AINPUT_EVENT_TYPE_MOTION != AInputEvent_getType(event))
        return 0;

    //The first finger is the mouse: its press, its moves and its release
    const int32_t action { AMOTION_EVENT_ACTION_MASK & AMotionEvent_getAction(event) };
    const int32_t
        x { static_cast<int32_t>(AMotionEvent_getX(event, 0)) },
        y { static_cast<int32_t>(AMotionEvent_getY(event, 0)) };

    switch(action)
    {
        case AMOTION_EVENT_ACTION_DOWN:
            PlatformBridge::Input::PushTouch(true, x, y);
        break;
        case AMOTION_EVENT_ACTION_MOVE:
            PlatformBridge::Input::PushTouchMove(x, y);
        break;
        case AMOTION_EVENT_ACTION_UP:
        case AMOTION_EVENT_ACTION_CANCEL:
            PlatformBridge::Input::PushTouch(false, x, y);
        break;
        default:
        break;
    }

    return 1;
}

bool RetroFuturaGUI::Surface::InitPlatform()
{
    if(!androidApp)
    {
        log(ANDROID_LOG_ERROR, "InitPlatform before android_main handed the app over");
        return false;
    }

    eglDisplay = eglGetDisplay(EGL_DEFAULT_DISPLAY);

    if(EGL_FALSE == eglInitialize(eglDisplay, nullptr, nullptr))
    {
        log(ANDROID_LOG_ERROR, "eglInitialize failed: 0x{:x}", eglGetError());
        return false;
    }

    //GLES 3, 8 bits a channel, and the depth and stencil the library draws with
    const EGLint configAttributes[]
    {
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT | EGL_PBUFFER_BIT,
        EGL_RED_SIZE, 8,
        EGL_GREEN_SIZE, 8,
        EGL_BLUE_SIZE, 8,
        EGL_ALPHA_SIZE, 8,
        EGL_DEPTH_SIZE, 24,
        EGL_STENCIL_SIZE, 8,
        EGL_NONE
    };

    EGLint configCount { 0 };

    if(EGL_FALSE == eglChooseConfig(eglDisplay, configAttributes, &eglConfig, 1, &configCount) || 0 == configCount)
    {
        log(ANDROID_LOG_ERROR, "No EGL config with GLES 3, RGBA 8 and depth 24 / stencil 8");
        return false;
    }

    const EGLint contextAttributes[] { EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE };
    eglContext = eglCreateContext(eglDisplay, eglConfig, EGL_NO_CONTEXT, contextAttributes);

    if(EGL_NO_CONTEXT == eglContext)
    {
        log(ANDROID_LOG_ERROR, "eglCreateContext failed: 0x{:x}", eglGetError());
        return false;
    }

    const EGLint idleAttributes[] { EGL_WIDTH, 1, EGL_HEIGHT, 1, EGL_NONE };
    eglIdleSurface = eglCreatePbufferSurface(eglDisplay, eglConfig, idleAttributes);
    createWindowSurface(androidApp->window);
    bindContext();

    log(ANDROID_LOG_INFO, "GL_RENDERER {}, GL_VERSION {}", reinterpret_cast<const char*>(glGetString(GL_RENDERER)), reinterpret_cast<const char*>(glGetString(GL_VERSION)));
    return true;
}

void RetroFuturaGUI::Surface::TerminatePlatform()
{
    if(EGL_NO_DISPLAY == eglDisplay)
        return;

    eglMakeCurrent(eglDisplay, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);

    if(EGL_NO_SURFACE != eglWindowSurface)
        eglDestroySurface(eglDisplay, eglWindowSurface);

    if(EGL_NO_SURFACE != eglIdleSurface)
        eglDestroySurface(eglDisplay, eglIdleSurface);

    if(EGL_NO_CONTEXT != eglContext)
        eglDestroyContext(eglDisplay, eglContext);

    eglTerminate(eglDisplay);
    eglDisplay = EGL_NO_DISPLAY;
    eglContext = EGL_NO_CONTEXT;
    eglWindowSurface = EGL_NO_SURFACE;
    eglIdleSurface = EGL_NO_SURFACE;
}

RetroFuturaGUI::Surface* RetroFuturaGUI::Surface::Create(const SurfaceSettings& settings, Surface*)
{
    if(EGL_NO_CONTEXT == eglContext)
    {
        log(ANDROID_LOG_ERROR, "Surface::Create before InitPlatform");
        return nullptr;
    }

    Surface* surface { new Surface() };
    Native* native { SurfaceAccess::NativeOf(surface) };

    if(!native)
        return surface;

    native->_IsVisible = settings._IsVisible;

    //The first surface is the screen. It waits for the window, so the app's first frame has something to draw into
    if(!screenSurface)
    {
        screenSurface = surface;
        native->_IsScreen = true;
        native->_IsVisible = true;

        while(EGL_NO_SURFACE == eglWindowSurface && androidApp && !androidApp->destroyRequested)
            pumpEvents(true);
    }

    MakeCurrent(surface);
    return surface;
}

void RetroFuturaGUI::Surface::Destroy(Surface* surface)
{
    if(!surface)
        return;

    if(screenSurface == surface)
        screenSurface = nullptr;

    if(currentSurface == surface)
        currentSurface = nullptr;

    delete surface;
}

RetroFuturaGUI::Surface::Surface()
: _native(std::make_unique<Native>())
{
}

RetroFuturaGUI::Surface::~Surface()
{
}

void RetroFuturaGUI::Surface::MakeCurrent(Surface* surface)
{
    //Every surface shares the one context, so only which surface counts as current changes
    currentSurface = surface;
    bindContext();
}

RetroFuturaGUI::Surface* RetroFuturaGUI::Surface::GetCurrent()
{
    return currentSurface;
}

void RetroFuturaGUI::Surface::PollEvents()
{
    pumpEvents(false);

    //Without a window there is nothing to draw: the app sleeps until the system hands one over or ends it
    while(androidApp && !androidApp->destroyRequested && EGL_NO_SURFACE == eglWindowSurface)
        pumpEvents(true);
}

void RetroFuturaGUI::Surface::SwapBuffers()
{
    if(!_native)
        return;

    if(!_native->_IsScreen)
        return;

    //Shown at EndFrame, so the popups drawn over the screen after its window are in the same frame
    isSwapPending = true;
}

void RetroFuturaGUI::Surface::EndFrame()
{
    if(!isSwapPending)
        return;

    isSwapPending = false;

    if(EGL_NO_SURFACE == eglWindowSurface)
        return;

    if(EGL_FALSE == eglSwapBuffers(eglDisplay, eglWindowSurface))
        log(ANDROID_LOG_WARN, "eglSwapBuffers failed: 0x{:x}", eglGetError());
}

bool RetroFuturaGUI::Surface::FillsScreen() const
{
    return true; //the screen, and every popup over it
}

bool RetroFuturaGUI::Surface::IsOverlay() const
{
    if(!_native)
        return false;

    return !_native->_IsScreen;
}

bool RetroFuturaGUI::Surface::ShouldClose() const
{
    if(!_native)
        return true;

    if(_native->_IsScreen && androidApp && androidApp->destroyRequested)
        return true;

    return _native->_ShouldClose;
}

void RetroFuturaGUI::Surface::SetShouldClose(const bool shouldClose)
{
    if(!_native)
        return;

    _native->_ShouldClose = shouldClose;

    //The screen closing ends the app, as its last window would on the desktop
    if(!_native->_IsScreen || !shouldClose || !androidApp)
        return;

    ANativeActivity_finish(androidApp->activity);
}

void RetroFuturaGUI::Surface::GetPosition(i32& x, i32& y) const
{
    x = 0;
    y = 0;
}

void RetroFuturaGUI::Surface::SetPosition(const i32, const i32)
{
}

void RetroFuturaGUI::Surface::GetSize(i32& width, i32& height) const
{
    if(!androidApp)
        return;

    if(!androidApp->window)
        return;

    //Every surface covers the screen, in the layout's pixels
    width = static_cast<i32>(std::lround(ANativeWindow_getWidth(androidApp->window) / contentScale));
    height = static_cast<i32>(std::lround(ANativeWindow_getHeight(androidApp->window) / contentScale));
}

void RetroFuturaGUI::Surface::GetFramebufferSize(i32& width, i32& height) const
{
    if(!androidApp)
        return;

    if(!androidApp->window)
        return;

    width = ANativeWindow_getWidth(androidApp->window);
    height = ANativeWindow_getHeight(androidApp->window);
}

f32 RetroFuturaGUI::Surface::GetContentScale() const
{
    return contentScale;
}

f32 RetroFuturaGUI::Surface::GetCurrentContentScale()
{
    return contentScale;
}

void RetroFuturaGUI::Surface::SetSize(const i32, const i32)
{
}

void RetroFuturaGUI::Surface::Show()
{
    if(!_native)
        return;

    _native->_IsVisible = true;
}

void RetroFuturaGUI::Surface::Hide()
{
    if(!_native)
        return;

    _native->_IsVisible = _native->_IsScreen;
}

void RetroFuturaGUI::Surface::Minimize()
{
}

void RetroFuturaGUI::Surface::Maximize()
{
}

void RetroFuturaGUI::Surface::Restore()
{
}

bool RetroFuturaGUI::Surface::IsVisible() const
{
    if(!_native)
        return false;

    return _native->_IsVisible;
}

bool RetroFuturaGUI::Surface::IsMinimized() const
{
    if(!_native)
        return false;

    //The screen counts as minimized while the app has no window, in the background
    return _native->_IsScreen && EGL_NO_SURFACE == eglWindowSurface;
}

bool RetroFuturaGUI::Surface::IsMaximized() const
{
    return false;
}

bool RetroFuturaGUI::Surface::IsFocused() const
{
    if(!_native)
        return false;

    return _native->_IsScreen;
}

void RetroFuturaGUI::Surface::Focus()
{
}

void RetroFuturaGUI::Surface::SetTitle(std::string_view)
{
}

void RetroFuturaGUI::Surface::SetOpacity(const f32)
{
}

void RetroFuturaGUI::Surface::SetMousePassthrough(const bool)
{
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
    //The finger in the screen's pixels, the layout's wanted
    if(!PlatformBridge::Input::GetMouseWindowPosition(x, y))
        return false;

    x = static_cast<i32>(std::lround(x / contentScale));
    y = static_cast<i32>(std::lround(y / contentScale));
    return true;
}

bool RetroFuturaGUI::Surface::IsUnderMouse() const
{
    if(!_native)
        return false;

    return _native->_IsVisible;
}

void RetroFuturaGUI::Surface::SetCursorIcon(const PlatformBridge::CursorIcon)
{
}

void RetroFuturaGUI::Surface::TakeKeyboardInput() const
{
    PlatformBridge::Input::SetActiveWindow(GetNativeId());
}

u64 RetroFuturaGUI::Surface::GetNativeId() const
{
    return 1; //the one screen
}

void RetroFuturaGUI::Surface::ShowInTaskbar(const bool)
{
}

void RetroFuturaGUI::Surface::SetOwner(const Surface*)
{
}

bool RetroFuturaGUI::Surface::RegisterDropTarget(PlatformBridge::DragDrop::DropTargetEvents)
{
    return false;
}

void RetroFuturaGUI::Surface::RevokeDropTarget()
{
}