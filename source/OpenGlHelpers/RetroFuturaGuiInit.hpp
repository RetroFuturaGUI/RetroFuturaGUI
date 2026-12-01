#pragma once
#include "IncludeHelper.hpp"
#include "BackgroundWork.hpp"
#include "ResourceManager.hpp"
#include "Surface.hpp"
#include <print>

namespace RetroFuturaGUI
{
    static inline constinit bool PlatformInitialized { false };

    /// @brief Starts the windowing system (GLFW on the desktop, EGL on Android). Safe to call only once per process.
    /// @return 0 on success, or -1 if it was already started or failed to start
    static i32 PlatformInit()
    {
        if(PlatformInitialized)
        {
            std::println("ERROR: the windowing system is already started");
            return -1;
        }

        if(!Surface::InitPlatform())
        {
            std::println("ERROR: the windowing system couldn't start");
            return -1;
        }

        PlatformInitialized = true;
        return 0;
    }

    /// @brief Ends the windowing system, releasing all windows and resources it owns, and the library's shared icons first.
    ///        Background jobs let go to finish on their own, such as a folder listing still running, get a moment to end
    ///        first, so none runs on while the program's static objects are destroyed
    static void PlatformTerminate()
    {
        BackgroundWork::WaitForLetGoJobs(std::chrono::milliseconds { 300 }); //a stopped job ends within moments; one stuck in the system is cut off as before
        ResourceManager::Release();
        Surface::TerminatePlatform();
        PlatformInitialized = false;
    }
}