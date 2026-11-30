/* GLFW's native window handles (glfwGetX11Window, glfwGetX11Display, glfwGetWin32Window), which the sources hand to
   PlatformBridge. Include it last, after the library's own headers.

   On Linux, glfw3native.h brings in Xlib, whose macros are plain words: None, Success, KeyPress, Bool, True, ... They
   would turn the library's own names (WheelParts::None, KeyPress, the Bool of TextTypes) into numbers in every file that
   includes them afterwards, so the ones RetroFuturaGUI uses as names are undefined again right after. Nothing past this
   point calls Xlib itself, so they aren't missed
*/
#pragma once

#if defined(TARGET_PLATFORM_LINUX)
    #define GLFW_EXPOSE_NATIVE_X11
#elif defined(TARGET_PLATFORM_WINDOWS)
    #define GLFW_EXPOSE_NATIVE_WIN32
#endif
#include <GLFW/glfw3native.h>

#if defined(TARGET_PLATFORM_LINUX)
    #undef None
    #undef Success
    #undef KeyPress
    #undef Status
    #undef Bool
    #undef True
    #undef False
    #undef Always
    #undef Above
    #undef Below
#endif