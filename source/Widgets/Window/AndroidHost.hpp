/* Android only: starts an app written in another language, which drives RetroFuturaGUI through the app's C interface (a
   binding). On the desktop that language's program starts first and loads the app's library. On Android, Android starts
   the app and android_main runs, so the generated RetroFuturaGUI_AppMain hands over to the host's code the APK holds.
   The host then calls InitRetroFuturaGUI, ConnectSlot, Draw and the rest as it does on the desktop
*/
#pragma once
#if defined(TARGET_PLATFORM_ANDROID)
#include <filesystem>
#include <string_view>

namespace RetroFuturaGUI::AndroidHost
{
    /// @brief Runs a host compiled into a library of its own (Rust, or C# through NativeAOT): loads lib<library>.so from the
    ///        APK and calls its entry, a void() C function, which returns once the app ends
    /// @return false when the library or its entry can't be found, which the log tells
    bool RunLibrary(const std::string_view library, const std::string_view entry);

    /// @brief Runs a Python host with the CPython the APK holds (libpython3.x.so, its standard library in PythonRuntime/
    ///        of the app's folder): the script as __main__, from its own folder, which is also on sys.path
    /// @param script The script's path in the app's folder, such as Python/main.py
    /// @return false when the interpreter can't be found or started, which the log tells
    bool RunPython(const std::filesystem::path& script);
}
#endif
