/* The app's link to Android, for the SingleScreen model's sources: android_native_app_glue's android_app, which
   AndroidMain.cpp gets when the system starts the app, and the callbacks Surface.cpp answers it with
*/
#pragma once
#include <android_native_app_glue.h>

namespace RetroFuturaGUI::AndroidApp
{
    /// @brief The app as the glue hands it over, or nullptr before android_main started
    android_app* Get();

    void Set(android_app* app);

    /// @brief The glue's command callback: the window coming and going, the app pausing and resuming
    void HandleCommand(android_app* app, const int32_t command);

    /// @brief The glue's input callback: touches and keys
    /// @return 1 for an event the app took, 0 to leave it to the system, such as the back key
    int32_t HandleInput(android_app* app, AInputEvent* event);
}

/// @brief The app's own start, which Roux generates into Start.cpp for Android. It runs the frames and returns once the app ends
extern "C" void RetroFuturaGUI_AppMain();
