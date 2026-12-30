// The hosts of the bindings on Android (AndroidHost.hpp). The host's library, and CPython's, are opened by name: Android
// finds them in the APK's lib/<ABI>/ folder, where the packing put them (cmake/AndroidHost.cmake)
#include "AndroidHost.hpp"
#include "AndroidApp.hpp"
#include "Paths.hpp"
#include <android/log.h>
#include <dlfcn.h>
#include <cstdlib>
#include <format>
#include <string>
#include <system_error>
#include "config.hpp"

namespace
{
    void logError(const std::string& text)
    {
        __android_log_write(ANDROID_LOG_ERROR, "RetroFuturaGUI", text.c_str());
    }

    std::string lastLoaderError()
    {
        const char* error { dlerror() };
        return error ? std::string { error } : std::string { "no reason given" };
    }

    /// @brief The folder android_main unpacked the app's files to, which the C interface's code finds its files in
    std::filesystem::path appFolder()
    {
        return PlatformBridge::Paths::GetModuleFolder();
    }

    /// @brief CPython's library, named after its version (libpython3.14.so), or nullptr when the APK holds none
    void* openPython()
    {
        for(uSize minor { 40 }; 8 <= minor; --minor)
        {
            const std::string name { std::format("libpython3.{}.so", minor) };

            //Global, so the extension modules Python opens later (_ctypes and the rest) find its functions
            if(void* library { dlopen(name.c_str(), RTLD_NOW | RTLD_GLOBAL) })
                return library;
        }

        return nullptr;
    }

    /// @brief A folder for temporary files: Android sets TMPDIR itself only from API level 33 on
    std::filesystem::path temporaryFolder()
    {
        android_app* app { RetroFuturaGUI::AndroidApp::Get() };

        if(!app)
            return appFolder().parent_path() / "tmp";

        if(!app->activity)
            return appFolder().parent_path() / "tmp";

        return std::filesystem::path { app->activity->internalDataPath }.parent_path() / "cache";
    }
}

bool RetroFuturaGUI::AndroidHost::RunLibrary(const std::string_view library, const std::string_view entry)
{
    const std::string fileName { std::format("lib{}.so", library) };
    void* handle { dlopen(fileName.c_str(), RTLD_NOW) };

    if(!handle)
    {
        logError(std::format("The binding's host library {} can't be loaded: {}", fileName, lastLoaderError()));
        return false;
    }

    using Entry = void (*)();
    const std::string entryName { entry };
    const Entry run { reinterpret_cast<Entry>(dlsym(handle, entryName.c_str())) };

    if(!run)
    {
        logError(std::format("{} has no entry {}: {}", fileName, entryName, lastLoaderError()));
        return false;
    }

    PlatformBridge::Paths::SetWorkingDir(appFolder().c_str());
    run();
    return true;
}

bool RetroFuturaGUI::AndroidHost::RunPython(const std::filesystem::path& script)
{
    const std::filesystem::path
        folder { appFolder() },
        home { folder / "PythonRuntime" },
        scriptPath { folder / script },
        temporary { temporaryFolder() };

    //Without its standard library CPython aborts the process as it starts, so the log says why first
    if(!std::filesystem::is_directory(home / "lib"))
    {
        logError(std::format("Python's standard library isn't in {}: the APK wasn't packed for Python (cmake/AndroidHost.cmake)", home.string()));
        return false;
    }

    if(!std::filesystem::is_regular_file(scriptPath))
    {
        logError(std::format("The binding's Python script {} is missing", scriptPath.string()));
        return false;
    }

    void* python { openPython() };

    if(!python)
    {
        logError(std::format("The APK holds no libpython3.x.so: {}", lastLoaderError()));
        return false;
    }

    using Initialize = void (*)(int);
    using RunString = int (*)(const char*);
    using Finalize = int (*)();
    const Initialize initialize { reinterpret_cast<Initialize>(dlsym(python, "Py_InitializeEx")) };
    const RunString runString { reinterpret_cast<RunString>(dlsym(python, "PyRun_SimpleString")) };
    const Finalize finalize { reinterpret_cast<Finalize>(dlsym(python, "Py_FinalizeEx")) };

    if(!initialize)
    {
        logError("libpython lacks Py_InitializeEx");
        return false;
    }

    if(!runString)
    {
        logError("libpython lacks PyRun_SimpleString");
        return false;
    }

    if(!finalize)
    {
        logError("libpython lacks Py_FinalizeEx");
        return false;
    }

    std::error_code error {};
    std::filesystem::create_directories(temporary, error);

    //Read by Python as it starts: where its library lies, where the script's modules are, and printing as it goes, which
    //android_main's pipe hands on to the log line by line
    setenv("PYTHONHOME", home.c_str(), 1);
    setenv("PYTHONPATH", scriptPath.parent_path().c_str(), 1);
    setenv("PYTHONUNBUFFERED", "1", 1);
    setenv("TMPDIR", temporary.c_str(), 0);
    setenv("RFG_PYTHON_SCRIPT", scriptPath.c_str(), 1);

    PlatformBridge::Paths::SetWorkingDir(appFolder().c_str());
    initialize(0); //0: the app keeps its signal handlers

    //The script as python main.py would run it. An exception it doesn't catch is printed, and SystemExit ends the process
    const int result
    {
        runString(
            "import os, runpy, sys\n"
            "script = os.environ['RFG_PYTHON_SCRIPT']\n"
            "sys.argv = [script]\n"
            "os.chdir(os.path.dirname(script))\n"
            "runpy.run_path(script, run_name='__main__')\n")
    };

    finalize();

    if(0 != result)
        logError(std::format("{} ended with an exception (printed above)", scriptPath.string()));

    return 0 == result;
}