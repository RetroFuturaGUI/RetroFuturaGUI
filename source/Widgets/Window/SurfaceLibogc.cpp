/* The GameCube's Surface. The television is the one screen. The first Surface is the screen, any later one (a popup's, ...) draws over it and shows nothing of its own.
 GX draws into the console's own picture memory. EndFrame copies the finished picture to one of two in main memory, and the television shows the one that isn't being written
*/
#include "Surface.hpp"
#include "AssetFiles.hpp"
#include "GxDraw.hpp"
#include "Input.hpp"
#include "Monitors.hpp"
#include "TelevisionOutput.hpp"
#include <array>
#include <cstdio>
#include <cstring>
#include <gccore.h>
#include <malloc.h>
#include <print>

struct RetroFuturaGUI::Surface::Native
{
    bool
        _IsScreen { false },
        _IsVisible { true },
        _ShouldClose { false };
};

namespace
{
    constexpr u32 commandBufferSize { 256 * 1024 }; //GX's own default
    constexpr f32 contentScale { 1.0f };
    constexpr i32 textMargin { 48 }; //televisions cut off some of the edges

    GXRModeObj* videoMode { nullptr };
    std::array<void*, 2> pictures { nullptr, nullptr };
    uSize nextPicture { 0 };
    void* commandBuffer { nullptr };

    RetroFuturaGUI::Surface
        * screenSurface { nullptr },
        * currentSurface { nullptr };

    bool
        isRunning { true }, //until the console's reset or power button is pressed
        isSwapPending { false }; //the screen's window has drawn its frame, which shows at EndFrame, after the popups over it

    /// @brief Copies the finished picture into the next one in main memory and clears GX's
    void copyPicture()
    {
        GX_DrawDone();
        GX_SetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE); //the copy clears only what may be written
        GX_SetColorUpdate(GX_TRUE);
        GX_CopyDisp(pictures[nextPicture], GX_TRUE);
        GX_DrawDone();
    }

    /// @brief Has GX copy its picture out the way the video mode shows it
    void setPictureCopy()
    {
        GX_SetDispCopySrc(0, 0, videoMode->fbWidth, videoMode->efbHeight);
        GX_SetDispCopyDst(videoMode->fbWidth, videoMode->xfbHeight);
        GX_SetDispCopyYScale(GX_GetYScaleFactor(videoMode->efbHeight, videoMode->xfbHeight));
        GX_SetCopyFilter(videoMode->aa, videoMode->sample_pattern, GX_TRUE, videoMode->vfilter);
        GX_SetFieldMode(videoMode->field_rendering, videoMode->viHeight == 2 * videoMode->xfbHeight ? GX_ENABLE : GX_DISABLE);
    }

    /// @brief Makes both pictures black. Used in place of VIDEO_SetBlack(true), which stops the picture for good in progressive scan at 50 Hz: the blanking it asks for there (1218 half lines) doesn't fit the console's register (1023)
    void blackenPictures()
    {
        for(void* picture : pictures)
            VIDEO_ClearFrameBuffer(videoMode, picture, COLOR_BLACK);
    }

    /// @brief Sends the television the video mode, with both pictures black at first
    void showVideoMode()
    {
        blackenPictures();
        VIDEO_Configure(videoMode);
        VIDEO_SetNextFramebuffer(pictures[0]);
        VIDEO_SetBlack(false);
        VIDEO_Flush();
        VIDEO_WaitVSync();
        nextPicture = 1; //the television shows the other one
    }

    /// @brief Changes to another video mode between two frames
    void switchVideoMode(GXRModeObj* mode)
    {
        if(!mode)
            return;

        blackenPictures(); //nothing of the change itself shows
        VIDEO_WaitVSync();

        videoMode = mode;
        showVideoMode();
        setPictureCopy();
    }

    /// @brief Shows what is missing until the files beside the app are there. libogc's own text needs no font of the app.
    ///        A console that is reset meanwhile goes on without them, and the app closes
    void waitForFiles()
    {
        if(RetroFuturaGUI::AssetFiles::FindBesideApp())
            return;

        const char* name { RetroFuturaGUI::AssetFiles::GetOwner()._Name };
        console_init(pictures[0], textMargin, textMargin, videoMode->fbWidth - 2 * textMargin, videoMode->xfbHeight - 2 * textMargin, videoMode->fbWidth * VI_DISPLAY_PIX_SZ);
        std::println("{} can't find its files.\n", name ? name : "The app");
        std::println("Put in its SD card (SD2SP2) or its disc.");
        std::println("The folder Assets with App.txt in it belongs on the disc,");
        std::println("or beside the program on the card.\n");
        std::println("Press A to look again.");
        std::fflush(stdout);
        PAD_Init();

        while(isRunning)
        {
            VIDEO_WaitVSync();
            PAD_ScanPads();
            isRunning = SYS_MainLoop();

            if(0 == (PAD_ButtonsDown(0) & PAD_BUTTON_A))
                continue;

            std::println("\nLooking...");
            std::fflush(stdout);

            if(RetroFuturaGUI::AssetFiles::FindBesideApp())
                break;

            std::println("They still aren't there. Press A to look again.");
            std::fflush(stdout);
        }

        SYS_STDIO_Report(true);
        blackenPictures();
    }

    /// @brief Starts GX with the video mode's sizes, filters and a black, farthest clear
    bool startGx()
    {
        commandBuffer = memalign(32, commandBufferSize);

        if(!commandBuffer)
            return false;

        std::memset(commandBuffer, 0, commandBufferSize);
        GX_Init(commandBuffer, commandBufferSize);
        GX_SetCopyClear(GXColor { .r = 0, .g = 0, .b = 0, .a = 255 }, GX_MAX_Z24);
        RetroFuturaGUI::GxDraw::SetViewport(videoMode->fbWidth, videoMode->efbHeight, videoMode->fbWidth);
        setPictureCopy();
        GX_SetPixelFmt(GX_PF_RGB8_Z24, GX_ZC_LINEAR);
        GX_SetDispCopyGamma(GX_GM_1_0);
        return true;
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

bool RetroFuturaGUI::Surface::InitPlatform()
{
    SYS_STDIO_Report(true); //what the library prints goes to the console's report port which Dolphin shows in its log
    AssetFiles::Mount();

    VIDEO_Init();
    videoMode = TelevisionOutput::start();

    if(!videoMode)
        return false;

    for(void*& picture : pictures)
    {
        void* cached { SYS_AllocateFramebuffer(TelevisionOutput::getLargestMode()) }; //room for every mode it can be switched to

        if(!cached)
            return false;

        picture = MEM_K0_TO_K1(cached); //past the processor's cache, as the television reads it
    }

    showVideoMode();
    waitForFiles();

    if(!startGx())
    {
        std::println("ERROR::SURFACE: no memory for GX's command buffer");
        return false;
    }

    //The first copy clears GX's picture, whose content is random until then
    copyPicture();

    PlatformBridge::Monitors::SetScreen(TelevisionOutput::getLayoutWidth(videoMode->fbWidth), videoMode->efbHeight, contentScale);
    return true;
}

void RetroFuturaGUI::Surface::TerminatePlatform()
{
    if(!commandBuffer)
        return;

    GX_DrawDone();
    blackenPictures();
    VIDEO_WaitVSync();
}

RetroFuturaGUI::Surface* RetroFuturaGUI::Surface::Create(const SurfaceSettings& settings, Surface*)
{
    if(!commandBuffer)
    {
        std::println("ERROR::SURFACE: Create before InitPlatform");
        return nullptr;
    }

    Surface* surface { new Surface() };
    Native* native { SurfaceAccess::NativeOf(surface) };

    if(!native)
        return surface;

    native->_IsVisible = settings._IsVisible;

    //The first surface is the screen
    if(!screenSurface)
    {
        screenSurface = surface;
        native->_IsScreen = true;
        native->_IsVisible = true;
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
    currentSurface = surface; //there is only one GX, so only which surface counts as current changes
}

RetroFuturaGUI::Surface* RetroFuturaGUI::Surface::GetCurrent()
{
    return currentSurface;
}

void RetroFuturaGUI::Surface::PollEvents()
{
    isRunning = SYS_MainLoop();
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
    copyPicture();
    GxDraw::EndFrame();
    VIDEO_SetNextFramebuffer(pictures[nextPicture]);
    VIDEO_Flush();
    VIDEO_WaitVSync(); //the television has switched to it after this, so the other one is free
    nextPicture = (nextPicture + 1) % pictures.size();

    //What the setters asked for during the frame. The windows take a new width as the next one starts
    const i32 previousWidth { TelevisionOutput::getLayoutWidth(videoMode->fbWidth) };
    switchVideoMode(TelevisionOutput::takeChange());
    const i32 width { TelevisionOutput::getLayoutWidth(videoMode->fbWidth) };

    if(previousWidth != width)
        PlatformBridge::Monitors::SetScreen(width, videoMode->efbHeight, contentScale);
}

bool RetroFuturaGUI::Surface::FillsScreen() const
{
    return true; //the screen and every popup over it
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

    if(_native->_IsScreen && !isRunning)
        return true;

    return _native->_ShouldClose;
}

void RetroFuturaGUI::Surface::SetShouldClose(const bool shouldClose)
{
    if(!_native)
        return;

    _native->_ShouldClose = shouldClose;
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
    if(!videoMode)
        return;

    width = TelevisionOutput::getLayoutWidth(videoMode->fbWidth); //wider than GX's picture for a widescreen television
    height = videoMode->efbHeight;
}

void RetroFuturaGUI::Surface::GetFramebufferSize(i32& width, i32& height) const
{
    if(!videoMode)
        return;

    width = videoMode->fbWidth;
    height = videoMode->efbHeight;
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
    return false;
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
    return PlatformBridge::Input::GetMouseWindowPosition(x, y);
}

bool RetroFuturaGUI::Surface::IsUnderMouse() const
{
    return false; //the console has no mouse. Might be used for custom Wii Remote over eithernet or EXI (or eyetracking)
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
    return 1;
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