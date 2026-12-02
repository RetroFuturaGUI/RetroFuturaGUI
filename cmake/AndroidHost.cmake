# Packs a binding's host into an Android app. On the desktop a Python, Rust or C# program starts first and loads the app's
# library (its C interface). On Android, Android starts the app, and the generated RetroFuturaGUI_AppMain hands over to the
# host (Widgets/Window/AndroidHost.hpp). This puts what that host needs into the APK:
#
#   Python: CPython's official Android build (python.org), its standard library in the assets as PythonRuntime/, its
#           libraries in lib/<ABI>/, and the project's scripts as Python/. The app runs Python/main.py.
#   Rust:   The host crate built for Android with the NDK's linker, as lib<NAME>.so. Its RetroFuturaGUI_HostMain runs the app.
#   CSharp: The host project compiled with .NET NativeAOT for linux-bionic, as lib<NAME>.so, exporting
#           RetroFuturaGUI_HostMain ([UnmanagedCallersOnly]). Microsoft marks NativeAOT on Android experimental.
#   Goose:  The host program compiled to C by goose on the build machine, and that C by the NDK, as lib<NAME>.so, whose
#           RetroFuturaGUI_HostMain (AndroidGooseHost.c) runs the program's main (GooseHost.cmake).
#
#   rfg_android_host(<target> LANGUAGE <Python|Rust|CSharp|Goose> CODE <folder> ASSETS <folder> NAME <host name>)
#
# CODE holds the host projects where Roux keeps them: Python/, RustProject/, CSharpProject/ and GooseProject/. ASSETS is
# the folder the APK's assets are packed from. Sets, in the caller's scope, RFG_ANDROID_HOST_TARGET (the target that makes
# the host, for rfg_add_apk's DEPENDS) and RFG_ANDROID_HOST_LIBRARIES (the .so files for its LIBRARIES).
#
# Roux's install scripts (Roux/packages/core/scripts/Install*.sh and .cmd) install what each language needs, and its Setup
# tab runs them from the Language row of its Android section: rustup's Android targets for Rust, CPython's Android
# packages for Python (into a cache all projects share, which this fills too when they're missing), a .NET SDK for C#.
# AndroidVersions.txt, next to this file, pins the versions for both.

set(RFG_ANDROID_HOST_LIST_DIR "${CMAKE_CURRENT_LIST_DIR}")

# Goose's host is built the same way on the desktop, so its own file. Included here, at file scope, as it enables C
include("${CMAKE_CURRENT_LIST_DIR}/GooseHost.cmake")

# AndroidVersions.txt as variables: RFG_ANDROID_VERSION_<KEY>
file(STRINGS "${CMAKE_CURRENT_LIST_DIR}/AndroidVersions.txt" _rfgAndroidVersionLines REGEX "^[A-Za-z0-9_]+=")

foreach(_rfgLine IN LISTS _rfgAndroidVersionLines)
    if(_rfgLine MATCHES "^([A-Za-z0-9_]+)=(.*)$")
        set("RFG_ANDROID_VERSION_${CMAKE_MATCH_1}" "${CMAKE_MATCH_2}")
    endif()
endforeach()

set(RFG_ANDROID_PYTHON_VERSION "${RFG_ANDROID_VERSION_PYTHON_VERSION}" CACHE STRING
    "The CPython Android build a Python binding's app holds (cmake/AndroidVersions.txt pins it)")
set(RFG_ANDROID_PYTHON_PACKAGE "" CACHE FILEPATH
    "A python-<version>-<arch>-linux-android.tar.gz to use instead of the shared cache's or python.org's")

# The cache Roux's InstallPython.sh and .cmd download into, and Roux's Setup tab looks in
if(CMAKE_HOST_WIN32)
    set(RFG_ANDROID_CACHE "$ENV{LOCALAPPDATA}/RetroFuturaGUI/Android")
elseif(DEFINED ENV{XDG_CACHE_HOME} AND NOT "$ENV{XDG_CACHE_HOME}" STREQUAL "")
    set(RFG_ANDROID_CACHE "$ENV{XDG_CACHE_HOME}/RetroFuturaGUI/Android")
else()
    set(RFG_ANDROID_CACHE "$ENV{HOME}/.cache/RetroFuturaGUI/Android")
endif()

# The bindings RetroFuturaGUI ships which the host projects use. Copied over theirs as the desktop build does
set(RFG_ANDROID_BINDINGS_DIR "${CMAKE_CURRENT_LIST_DIR}/../Resources/Bindings")

function(rfg_android_host target)
    cmake_parse_arguments(PARSE_ARGV 1 HOST "" "LANGUAGE;CODE;ASSETS;NAME" "")

    if(HOST_LANGUAGE STREQUAL "Python")
        _rfg_android_python("${target}")
    elseif(HOST_LANGUAGE STREQUAL "Rust")
        _rfg_android_rust("${target}")
    elseif(HOST_LANGUAGE STREQUAL "CSharp")
        _rfg_android_csharp("${target}")
    elseif(HOST_LANGUAGE STREQUAL "Goose")
        rfg_goose_host("${target}" CODE "${HOST_CODE}" NAME "${HOST_NAME}")
        set(RFG_ANDROID_HOST_TARGET "${RFG_GOOSE_HOST_TARGET}")
        set(RFG_ANDROID_HOST_LIBRARIES "${RFG_GOOSE_HOST_LIBRARIES}")
    else()
        message(FATAL_ERROR "rfg_android_host: no Android host for the language '${HOST_LANGUAGE}' (Python, Rust, CSharp or Goose)")
    endif()

    set(RFG_ANDROID_HOST_TARGET "${RFG_ANDROID_HOST_TARGET}" PARENT_SCOPE)
    set(RFG_ANDROID_HOST_LIBRARIES "${RFG_ANDROID_HOST_LIBRARIES}" PARENT_SCOPE)
endfunction()

# Python...

function(_rfg_android_python target)
    if(ANDROID_ABI STREQUAL "arm64-v8a")
        set(arch "aarch64")
    elseif(ANDROID_ABI STREQUAL "x86_64")
        set(arch "x86_64")
    else()
        message(FATAL_ERROR "rfg_android_host: python.org builds CPython for arm64-v8a and x86_64 only, not ${ANDROID_ABI}")
    endif()

    set(version "${RFG_ANDROID_PYTHON_VERSION}")
    string(REGEX MATCH "^[0-9]+\\.[0-9]+" shortVersion "${version}")
    set(deps "${CMAKE_BINARY_DIR}/_deps")
    set(packageName "python-${version}-${arch}-linux-android")

    # The package from the shared cache, downloaded there once, checked against the hash Versions.txt has for it (none when another version was chosen than Versions.txt pins)
    if(RFG_ANDROID_PYTHON_PACKAGE)
        set(package "${RFG_ANDROID_PYTHON_PACKAGE}")
    else()
        set(package "${RFG_ANDROID_CACHE}/${packageName}.tar.gz")
        set(hashCheck "")

        if(version STREQUAL RFG_ANDROID_VERSION_PYTHON_VERSION AND RFG_ANDROID_VERSION_PYTHON_SHA256_${arch})
            set(hashCheck EXPECTED_HASH "SHA256=${RFG_ANDROID_VERSION_PYTHON_SHA256_${arch}}")
        endif()

        if(NOT EXISTS "${package}")
            set(url "https://www.python.org/ftp/python/${version}/${packageName}.tar.gz")
            message(STATUS "Downloading ${url}")
            file(DOWNLOAD "${url}" "${package}.part" ${hashCheck} STATUS downloadStatus)
            list(GET downloadStatus 0 downloadCode)

            if(NOT 0 EQUAL downloadCode)
                file(REMOVE "${package}.part")
                list(GET downloadStatus 1 downloadMessage)
                message(FATAL_ERROR "rfg_android_host: ${url} couldn't be downloaded (${downloadMessage}). Run "
                    "Roux's InstallPython (Setup: Android, Language), or set RFG_ANDROID_PYTHON_PACKAGE to a copy of it")
            endif()

            file(RENAME "${package}.part" "${package}")
        endif()
    endif()

    # Unpacked once, and the standard library staged without what an app doesn't run. The tests, IDLE, Tk, pip's installer, the build's configuration and the compiled caches
    set(unpacked "${deps}/${packageName}")
    set(stage "${deps}/${packageName}-stage")

    if(NOT EXISTS "${stage}/.staged")
        file(REMOVE_RECURSE "${unpacked}" "${stage}")
        file(ARCHIVE_EXTRACT INPUT "${package}" DESTINATION "${unpacked}")

        if(NOT EXISTS "${unpacked}/prefix/lib/python${shortVersion}")
            message(FATAL_ERROR "rfg_android_host: ${package} holds no prefix/lib/python${shortVersion}: not a CPython Android package")
        endif()

        file(COPY "${unpacked}/prefix/lib/python${shortVersion}" DESTINATION "${stage}/PythonRuntime/lib"
            PATTERN "__pycache__" EXCLUDE
            PATTERN "test" EXCLUDE
            PATTERN "tests" EXCLUDE
            PATTERN "idlelib" EXCLUDE
            PATTERN "tkinter" EXCLUDE
            PATTERN "turtledemo" EXCLUDE
            PATTERN "ensurepip" EXCLUDE
            PATTERN "config-*" EXCLUDE
            PATTERN "_test*" EXCLUDE
            PATTERN "xx*" EXCLUDE)
        file(WRITE "${stage}/.staged" "${version}\n")
    endif()

    # CPython's library and the ones it links (OpenSSL and SQLite, renamed *_python.so so they can't clash with others')
    file(GLOB libraries "${unpacked}/prefix/lib/libpython${shortVersion}.so" "${unpacked}/prefix/lib/lib*_python.so")

    # Copied on every build, so a changed script arrives: the runtime, the project's scripts, and the binding over them
    set(hostTarget "${target}PythonHost")
    add_custom_target("${hostTarget}"
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "${stage}/PythonRuntime" "${HOST_ASSETS}/PythonRuntime"
        COMMAND "${CMAKE_COMMAND}"
            "-DSOURCE=${HOST_CODE}/Python"
            "-DDESTINATION=${HOST_ASSETS}/Python"
            "-DBINDING=${RFG_ANDROID_BINDINGS_DIR}/RetroFuturaGuiBinding.py"
            -P "${RFG_ANDROID_HOST_LIST_DIR}/AndroidHostScripts.cmake"
        COMMENT "Staging Python ${version} and the Python host for the APK"
        VERBATIM
    )

    set(RFG_ANDROID_HOST_TARGET "${hostTarget}" PARENT_SCOPE)
    set(RFG_ANDROID_HOST_LIBRARIES "${libraries}" PARENT_SCOPE)
endfunction()

# Rust...

function(_rfg_android_rust target)
    # Rust's target, and the NDK's clang that links for it at the app's API level
    if(ANDROID_ABI STREQUAL "arm64-v8a")
        set(rustTarget "aarch64-linux-android")
        set(clangTarget "aarch64-linux-android")
    elseif(ANDROID_ABI STREQUAL "x86_64")
        set(rustTarget "x86_64-linux-android")
        set(clangTarget "x86_64-linux-android")
    elseif(ANDROID_ABI STREQUAL "armeabi-v7a")
        set(rustTarget "armv7-linux-androideabi")
        set(clangTarget "armv7a-linux-androideabi")
    elseif(ANDROID_ABI STREQUAL "x86")
        set(rustTarget "i686-linux-android")
        set(clangTarget "i686-linux-android")
    else()
        message(FATAL_ERROR "rfg_android_host: no Rust target for ${ANDROID_ABI}")
    endif()

    find_program(RFG_CARGO cargo HINTS "$ENV{HOME}/.cargo/bin" "$ENV{USERPROFILE}/.cargo/bin")

    if(NOT RFG_CARGO)
        message(FATAL_ERROR "rfg_android_host: cargo isn't installed (Setup.md, section 7)")
    endif()

    if(CMAKE_HOST_WIN32)
        set(linker "${ANDROID_TOOLCHAIN_ROOT}/bin/${clangTarget}${ANDROID_PLATFORM_LEVEL}-clang.cmd")
    else()
        set(linker "${ANDROID_TOOLCHAIN_ROOT}/bin/${clangTarget}${ANDROID_PLATFORM_LEVEL}-clang")
    endif()

    string(TOUPPER "${rustTarget}" linkerVariable)
    string(REPLACE "-" "_" linkerVariable "CARGO_TARGET_${linkerVariable}_LINKER")
    set(cargoFolder "${CMAKE_BINARY_DIR}/cargo")

    if(CMAKE_BUILD_TYPE STREQUAL "Debug" OR NOT CMAKE_BUILD_TYPE)
        set(profile "debug")
        set(profileFlag "")
    else()
        set(profile "release")
        set(profileFlag "--release")
    endif()

    set(project "${HOST_CODE}/RustProject")
    set(hostTarget "${target}RustHost")
    add_custom_target("${hostTarget}"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${RFG_ANDROID_BINDINGS_DIR}/RetroFuturaGuiBinding.rs" "${project}/src/RetroFuturaGuiBinding.rs"
        COMMAND "${CMAKE_COMMAND}" -E env "${linkerVariable}=${linker}" "CARGO_TARGET_DIR=${cargoFolder}"
            "${RFG_CARGO}" build --manifest-path "${project}/Cargo.toml" --lib --target "${rustTarget}" ${profileFlag}
        COMMENT "Building the Rust host for ${rustTarget}"
        VERBATIM
    )

    set(RFG_ANDROID_HOST_TARGET "${hostTarget}" PARENT_SCOPE)
    set(RFG_ANDROID_HOST_LIBRARIES "${cargoFolder}/${rustTarget}/${profile}/lib${HOST_NAME}.so" PARENT_SCOPE)
endfunction()

# C#...

function(_rfg_android_csharp target)
    if(ANDROID_ABI STREQUAL "arm64-v8a")
        set(runtime "linux-bionic-arm64")
    elseif(ANDROID_ABI STREQUAL "x86_64")
        set(runtime "linux-bionic-x64")
    else()
        message(FATAL_ERROR "rfg_android_host: NativeAOT builds for arm64-v8a and x86_64 only, not ${ANDROID_ABI}")
    endif()

    find_program(RFG_DOTNET dotnet HINTS "$ENV{DOTNET_ROOT}" "$ENV{HOME}/.dotnet")

    if(NOT RFG_DOTNET)
        message(FATAL_ERROR "rfg_android_host: the .NET SDK isn't installed (Setup.md, section 7)")
    endif()

    file(GLOB projects "${HOST_CODE}/CSharpProject/*.csproj")
    list(LENGTH projects projectCount)

    if(NOT 1 EQUAL projectCount)
        message(FATAL_ERROR "rfg_android_host: ${HOST_CODE}/CSharpProject should hold one .csproj, it holds ${projectCount}")
    endif()

    list(GET projects 0 project)
    get_filename_component(projectFolder "${project}" DIRECTORY)
    get_filename_component(assemblyName "${project}" NAME_WE)

    if(CMAKE_BUILD_TYPE STREQUAL "Debug" OR NOT CMAKE_BUILD_TYPE)
        set(configuration "Debug")
    else()
        set(configuration "Release")
    endif()

    # NativeAOT links with the clang it finds on PATH: the NDK's, which knows the target from --target in the flags .NET
    # passes. A library (NativeLib=Shared) exports the [UnmanagedCallersOnly] entry. Android has no ICU, so the invariant globalization
    set(publishFolder "${CMAKE_BINARY_DIR}/dotnet/${runtime}")

    if(CMAKE_HOST_WIN32)
        set(pathSeparator ";")
    else()
        set(pathSeparator ":")
    endif()

    set(hostTarget "${target}CSharpHost")
    add_custom_target("${hostTarget}"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${RFG_ANDROID_BINDINGS_DIR}/RetroFuturaGuiBinding.cs" "${projectFolder}/RetroFuturaGuiBinding.cs"
        COMMAND "${CMAKE_COMMAND}" -E env "PATH=${ANDROID_TOOLCHAIN_ROOT}/bin${pathSeparator}$ENV{PATH}"
            "${RFG_DOTNET}" publish "${project}" -c "${configuration}" -r "${runtime}" -o "${publishFolder}"
                -p:PublishAot=true -p:NativeLib=Shared -p:OutputType=Library
                -p:PublishAotUsingRuntimePack=true -p:DisableUnsupportedError=true
                -p:InvariantGlobalization=true -p:StripSymbols=true
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${publishFolder}/${assemblyName}.so" "${publishFolder}/lib${HOST_NAME}.so"
        COMMENT "Building the C# host with NativeAOT for ${runtime}"
        VERBATIM
    )

    set(RFG_ANDROID_HOST_TARGET "${hostTarget}" PARENT_SCOPE)
    set(RFG_ANDROID_HOST_LIBRARIES "${publishFolder}/lib${HOST_NAME}.so" PARENT_SCOPE)
endfunction()