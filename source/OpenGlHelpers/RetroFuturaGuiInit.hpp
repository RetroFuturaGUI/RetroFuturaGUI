#pragma once
#include "IncludeHelper.hpp"
#include "BackgroundWork.hpp"
#include "ResourceManager.hpp"
#include <print>

namespace RetroFuturaGUI
{
    static inline constinit bool GlfwInitialized { false };

    /// @brief Initializes GLFW. Safe to call only once per process.
    /// @return 0 on success, or -1 if GLFW was already initialized or failed to start.
    static i32 GlfwInit()
    {
        if(GlfwInitialized)
        {
            std::println("ERROR: glfw already initialized");
            return -1;
        }

#if defined(TARGET_PLATFORM_LINUX)
        // PlatformBridge's Linux side speaks X11 (glfwGetX11Window, glfwGetX11Display). GLFW 3.4 would take Wayland in a
        // Wayland session, where those return nothing, so X11 is asked for: XWayland runs it there
        glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_X11);
#endif

        if (!glfwInit())
        {
            std::println("ERROR: glfw couldn't start");
            return -1;
        }

        GlfwInitialized = true;
        return 0;
    }

    /// @brief Terminates GLFW, releasing all windows and resources it owns, and the library's shared icons first. Background
    ///        jobs let go to finish on their own, such as a folder listing still running, get a moment to end first, so none
    ///        runs on while the program's static objects are destroyed
    static void GlfwTerminate()
    {
        BackgroundWork::WaitForLetGoJobs(std::chrono::milliseconds { 300 }); //a stopped job ends within moments; one stuck in the system is cut off as before
        ResourceManager::Release();
        glfwTerminate();
    }
}