# Builds a Goose binding's host. goose compiles the project's host program (GooseProject/main.goose and the files it
# imports, with RetroFuturaGUI's binding copied in next to them) to one C file that holds the Goose runtime too
# (--standalone), and CMake compiles that C with the build's own C compiler, so it builds wherever the app does:
#
#   Desktop: an executable <NAME>, beside <target>'s library, which it opens by its bare name. An rpath of its own folder
#            finds it there on Linux and macOS; Windows looks in the program's folder first anyway. Start it to run the app.
#   Android: lib<NAME>.so, which the app's RetroFuturaGUI_AppMain opens and runs through RetroFuturaGUI_HostMain
#            (AndroidGooseHost.c), as it does Rust's and C#'s. The app loaded its own library already, which the binding
#            opens by the same bare name.
#
#   rfg_goose_host(<target> CODE <folder> NAME <host name>)
#
# CODE holds the host projects where Roux keeps them; this one is GooseProject/. Sets, in the caller's scope,
# RFG_GOOSE_HOST_TARGET (the host's target) and RFG_GOOSE_HOST_LIBRARIES (on Android, the .so for rfg_add_apk's LIBRARIES).
#
# goose is RFG_GOOSE when that's set, else the one on PATH (a release unpacked there, or brew install goose-lang). Without
# either, the release pinned below is downloaded once into a cache all projects share, checked against its hash, and used
# from there. Goose has no editions, so whichever goose builds the host: its runtime goes into the C, so nothing else of it
# needs to match.

# The generated C is C, which a C++ project may not have enabled. Only at file scope, so not in the function
enable_language(C)

set(RFG_GOOSE_HOST_LIST_DIR "${CMAKE_CURRENT_LIST_DIR}")
set(RFG_GOOSE_BINDING "${CMAKE_CURRENT_LIST_DIR}/../Resources/Bindings/RetroFuturaGuiBinding.goose")

# The release downloaded when no goose is installed, and its archives' SHA-256 (the release publishes none)
set(RFG_GOOSE_RELEASE "v2026.4")
set(RFG_GOOSE_SHA256_linux-x64 "559ad7572df89fcd1273512d8679528bcdf876c252ec1f31608d3808b24125b3")
set(RFG_GOOSE_SHA256_macos-arm64 "8ef0b5a864a719bd095b8376bed069d0edc77a0ce8f3cb9d59fdf87291a3a922")
set(RFG_GOOSE_SHA256_macos-x64 "471beefd5787ff96b68c1a059ac4de0973a86a540efda9f2b084b540b5d73db0")
set(RFG_GOOSE_SHA256_windows-x64 "87ceb0ff2394e0ac4154b6c6b865c084cadbf236558cc956b114f37d6e619cdb")

# The cache it's unpacked into, beside AndroidHost.cmake's: <cache>/RetroFuturaGUI/Goose
if(CMAKE_HOST_WIN32)
    set(RFG_GOOSE_CACHE "$ENV{LOCALAPPDATA}/RetroFuturaGUI/Goose")
elseif(DEFINED ENV{XDG_CACHE_HOME} AND NOT "$ENV{XDG_CACHE_HOME}" STREQUAL "")
    set(RFG_GOOSE_CACHE "$ENV{XDG_CACHE_HOME}/RetroFuturaGUI/Goose")
else()
    set(RFG_GOOSE_CACHE "$ENV{HOME}/.cache/RetroFuturaGUI/Goose")
endif()

# Sets RFG_GOOSE to the pinned release's goose for the computer that builds, downloading and unpacking it the first time
function(_rfg_goose_download)
    string(TOLOWER "${CMAKE_HOST_SYSTEM_PROCESSOR}" processor)

    if(processor MATCHES "^(x86_64|amd64|x64)$")
        set(architecture "x64")
    elseif(processor MATCHES "^(arm64|aarch64)$")
        set(architecture "arm64")
    else()
        set(architecture "${processor}")
    endif()

    if(CMAKE_HOST_WIN32)
        set(platform "windows-${architecture}")
        set(extension "zip")
        set(executable "goose.exe")
    elseif(CMAKE_HOST_APPLE)
        set(platform "macos-${architecture}")
        set(extension "tar.gz")
        set(executable "goose")
    else()
        set(platform "linux-${architecture}")
        set(extension "tar.gz")
        set(executable "goose")
    endif()

    set(name "goose-${RFG_GOOSE_RELEASE}-${platform}")
    set(goose "${RFG_GOOSE_CACHE}/${name}/${executable}")

    if(NOT RFG_GOOSE_SHA256_${platform})
        message(FATAL_ERROR "rfg_goose_host: goose isn't installed, and Goose's releases have none for ${platform}. Build it "
            "(https://github.com/aardappel/goose) and put it on PATH, or set RFG_GOOSE to it")
    endif()

    if(NOT EXISTS "${goose}")
        set(archive "${RFG_GOOSE_CACHE}/${name}.${extension}")
        set(url "https://github.com/aardappel/goose/releases/download/${RFG_GOOSE_RELEASE}/${name}.${extension}")
        message(STATUS "goose isn't installed: downloading ${url}")
        file(DOWNLOAD "${url}" "${archive}.part" EXPECTED_HASH "SHA256=${RFG_GOOSE_SHA256_${platform}}" STATUS downloadStatus)
        list(GET downloadStatus 0 downloadCode)

        if(NOT 0 EQUAL downloadCode)
            file(REMOVE "${archive}.part")
            list(GET downloadStatus 1 downloadMessage)
            message(FATAL_ERROR "rfg_goose_host: goose isn't installed, and ${url} couldn't be downloaded (${downloadMessage}). "
                "Unpack a release (https://github.com/aardappel/goose/releases) and put its folder on PATH, or set RFG_GOOSE to its goose")
        endif()

        # Unpacked beside the archive: the release's folder holds goose with the standard library and runtime it needs
        file(ARCHIVE_EXTRACT INPUT "${archive}.part" DESTINATION "${RFG_GOOSE_CACHE}")
        file(REMOVE "${archive}.part")

        if(NOT EXISTS "${goose}")
            message(FATAL_ERROR "rfg_goose_host: ${url} holds no ${name}/${executable}")
        endif()
    endif()

    set(RFG_GOOSE "${goose}" CACHE FILEPATH "The goose that compiles a Goose binding's host to C" FORCE)
endfunction()

function(rfg_goose_host target)
    cmake_parse_arguments(PARSE_ARGV 1 HOST "" "CODE;NAME" "")

    find_program(RFG_GOOSE goose DOC "The goose that compiles a Goose binding's host to C")

    if(NOT RFG_GOOSE)
        _rfg_goose_download()
    endif()

    message(STATUS "Goose: ${RFG_GOOSE}")

    set(project "${HOST_CODE}/GooseProject")

    if(NOT EXISTS "${project}/main.goose")
        message(FATAL_ERROR "rfg_goose_host: ${project} holds no main.goose, the host program")
    endif()

    # Every .goose file of the project, so a changed one compiles the C again. The binding is RetroFuturaGUI's, copied over
    # the project's on every compile as the other bindings are
    file(GLOB sources CONFIGURE_DEPENDS "${project}/*.goose")
    list(FILTER sources EXCLUDE REGEX "/RetroFuturaGuiBinding\\.goose$")
    set(generated "${CMAKE_BINARY_DIR}/goose/${HOST_NAME}.c")

    # --debug turns on Goose's overflow, range and tag checks
    add_custom_command(OUTPUT "${generated}"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${RFG_GOOSE_BINDING}" "${project}/RetroFuturaGuiBinding.goose"
        COMMAND "${RFG_GOOSE}" --standalone "$<$<CONFIG:Debug>:--debug>" -o "${generated}" "${project}/main.goose"
        DEPENDS ${sources} "${RFG_GOOSE_BINDING}"
        WORKING_DIRECTORY "${project}"
        COMMENT "Compiling the Goose host to C"
        VERBATIM
    )

    set(hostTarget "${target}GooseHost")

    if(ANDROID)
        # The program's main becomes a function AndroidGooseHost.c calls
        add_library("${hostTarget}" SHARED "${generated}" "${RFG_GOOSE_HOST_LIST_DIR}/AndroidGooseHost.c")
        target_compile_definitions("${hostTarget}" PRIVATE main=goose_program_main)
        target_link_libraries("${hostTarget}" PRIVATE m dl)
        set_target_properties("${hostTarget}" PROPERTIES OUTPUT_NAME "${HOST_NAME}" LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/goose")
        set(RFG_GOOSE_HOST_LIBRARIES "${CMAKE_BINARY_DIR}/goose/lib${HOST_NAME}.so" PARENT_SCOPE)
    else()
        find_package(Threads REQUIRED)
        add_executable("${hostTarget}" "${generated}")
        target_link_libraries("${hostTarget}" PRIVATE Threads::Threads ${CMAKE_DL_LIBS})

        if(NOT WIN32)
            target_link_libraries("${hostTarget}" PRIVATE m)
        endif()

        set_target_properties("${hostTarget}" PROPERTIES
            OUTPUT_NAME "${HOST_NAME}"
            RUNTIME_OUTPUT_DIRECTORY "$<TARGET_FILE_DIR:${target}>"
            BUILD_RPATH "$<IF:$<PLATFORM_ID:Darwin>,@loader_path,$ORIGIN>")
        add_dependencies("${hostTarget}" "${target}")
        set(RFG_GOOSE_HOST_LIBRARIES "" PARENT_SCOPE)
    endif()

    set(RFG_GOOSE_HOST_TARGET "${hostTarget}" PARENT_SCOPE)
endfunction()
