// Where Android starts the app: android_native_app_glue calls android_main on the app's own thread. It hands the app to the
// Surface, unpacks the app's files out of the APK, and runs the app's start, which Roux generates (RetroFuturaGUI_AppMain).
//
// The APK's assets can't be read as files, and a folder in them can't even be listed, so the packaging writes the list of
// files into rfg_assets.txt (cmake/AndroidPackage.cmake). A stamp first, then one path a line. They are unpacked into the
// app's own folder once, and again whenever the stamp changes, so ShaderSource, Resources and Assets lie next to "the
// program" as on the desktop, and everything that opens a file works unchanged.
#include "AndroidApp.hpp"
#include "Android.hpp"
#include "Paths.hpp"
#include <android/asset_manager.h>
#include <android/log.h>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <thread>
#include <unistd.h>
#include <vector>

namespace
{
    constexpr const char* assetListName { "rfg_assets.txt" };

    void logInfo(const std::string& text)
    {
        __android_log_write(ANDROID_LOG_INFO, "RetroFuturaGUI", text.c_str());
    }

    /// @brief Sends what the library prints (std::println, a shader's compile errors among it) to the log, since an Android
    ///        app's standard output and error lead nowhere: adb logcat -s RetroFuturaGUI shows both
    void printToLog()
    {
        int pipeEnds[2] {};

        if(0 != pipe(pipeEnds))
            return;

        std::setvbuf(stdout, nullptr, _IOLBF, 0);
        std::setvbuf(stderr, nullptr, _IONBF, 0);
        dup2(pipeEnds[1], STDOUT_FILENO);
        dup2(pipeEnds[1], STDERR_FILENO);

        std::thread([readEnd = pipeEnds[0]]()
        {
            std::string line {};
            char buffer[512];

            for(ssize_t count { 0 }; 0 < (count = read(readEnd, buffer, sizeof(buffer)));)
            {
                for(ssize_t index { 0 }; count > index; ++index)
                {
                    if('\n' != buffer[index])
                    {
                        line += buffer[index];
                        continue;
                    }

                    __android_log_write(ANDROID_LOG_INFO, "RetroFuturaGUI", line.c_str());
                    line.clear();
                }
            }
        }).detach();
    }

    /// @brief An asset's whole content, empty when it can't be read
    std::string readAsset(AAssetManager* manager, const std::string& name)
    {
        if(!manager)
            return {};

        AAsset* asset { AAssetManager_open(manager, name.c_str(), AASSET_MODE_STREAMING) };

        if(!asset)
            return {};

        std::string content(static_cast<size_t>(AAsset_getLength64(asset)), '\0');
        const int read { AAsset_read(asset, content.data(), content.size()) };
        AAsset_close(asset);

        if(0 > read)
            return {};

        content.resize(static_cast<size_t>(read));
        return content;
    }

    /// @brief Unpacks the files rfg_assets.txt lists into the folder, unless the folder holds them from the same build already
    void unpackAssets(AAssetManager* manager, const std::filesystem::path& folder)
    {
        if(!manager)
            return;

        std::istringstream list { readAsset(manager, assetListName) };
        std::string stamp {};
        std::getline(list, stamp);

        const std::filesystem::path stampPath { folder / ".rfg_stamp" };
        std::string unpackedStamp {};
        std::getline(std::ifstream { stampPath } >> std::ws, unpackedStamp);

        if(!stamp.empty() && stamp == unpackedStamp)
            return;

        std::error_code error {};
        std::filesystem::remove_all(folder, error);
        std::filesystem::create_directories(folder, error);
        std::size_t count { 0 };

        for(std::string name {}; std::getline(list, name);)
        {
            if(name.empty())
                continue;

            const std::filesystem::path target { folder / name };
            std::filesystem::create_directories(target.parent_path(), error);
            const std::string content { readAsset(manager, name) };
            std::ofstream { target, std::ios::binary }.write(content.data(), static_cast<std::streamsize>(content.size()));
            ++count;
        }

        std::ofstream { stampPath } << stamp << '\n';
        logInfo("Unpacked " + std::to_string(count) + " files to " + folder.string());
    }
}

void android_main(android_app* app)
{
    if(!app)
        return;

    if(!app->activity)
        return;

    printToLog();
    RetroFuturaGUI::AndroidApp::Set(app);
    PlatformBridge::Android::SetActivity(app->activity); //for what PlatformBridge asks Java: permissions, keyboard, clipboard
    PlatformBridge::Android::UseMediaVolume();
    app->onAppCmd = &RetroFuturaGUI::AndroidApp::HandleCommand;
    app->onInputEvent = &RetroFuturaGUI::AndroidApp::HandleInput;

    const std::filesystem::path appFolder { std::filesystem::path { app->activity->internalDataPath } / "app" };
    unpackAssets(app->activity->assetManager, appFolder);
    PlatformBridge::Paths::SetAppFolder(appFolder);

    RetroFuturaGUI_AppMain();

    //The library's state lives in statics, made for one run per process. Android may keep the process and start the app in it
    //again, so the process ends with the app
    logInfo("The app ended");
    std::exit(0);
}