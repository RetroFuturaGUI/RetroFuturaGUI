# Puts files beside a console's program, which loads them only while a scene needs them.
#
#   rfg_place_assets(<target> <identifier> <version> [<file> <its name beside the app>]...)
#
#   rfg_place_assets("MyApp" "com.example.myapp" "0.1.0" "${CMAKE_CURRENT_SOURCE_DIR}/Logo.png.gx" "Assets/Images/Logo.png.gx")
#
# Each file is copied into the build folder next to the program, whenever it changed. Assets/App.txt says which app they
# belong to, and the program is told to look for it (Libogc/AssetFiles.hpp). <target>BesideFiles.txt lists them all, for Roux
# to put them on a disc. Without any files the program looks for none. Files an earlier configure put there and this one
# doesn't are removed

function(rfg_place_assets target identifier version)
    set(assets ${ARGN})
    set(folder "${CMAKE_CURRENT_BINARY_DIR}")
    set(list "${folder}/${target}BesideFiles.txt")
    set(names "")
    set(copies "")
    set(old "")

    if(EXISTS "${list}")
        file(STRINGS "${list}" old ENCODING UTF-8)
    endif()

    if(assets)
        set(names "Assets/App.txt")
        file(CONFIGURE OUTPUT "${folder}/Assets/App.txt" CONTENT "${identifier}\n${version}\n" @ONLY NEWLINE_STYLE LF)
    endif()

    while(assets)
        list(LENGTH assets remaining)

        if(remaining LESS 2)
            message(FATAL_ERROR "rfg_place_assets: ${assets} has no name beside the app")
        endif()

        list(POP_FRONT assets file name)

        if(NOT EXISTS "${file}" OR IS_DIRECTORY "${file}")
            message(FATAL_ERROR "rfg_place_assets: there is no file ${file}")
        endif()

        get_filename_component(subfolder "${folder}/${name}" DIRECTORY)
        file(MAKE_DIRECTORY "${subfolder}")

        add_custom_command(
            OUTPUT "${folder}/${name}"
            COMMAND "${CMAKE_COMMAND}" -E copy "${file}" "${folder}/${name}"
            DEPENDS "${file}"
            COMMENT "Placing ${name} beside ${target}"
            VERBATIM
        )
        list(APPEND names "${name}")
        list(APPEND copies "${folder}/${name}")
    endwhile()

    # Only in the two folders this function fills, whatever the list says
    foreach(name IN LISTS old)
        if(name IN_LIST names OR NOT name MATCHES "^(Assets|Resources)/" OR name MATCHES "(^|/)\\.\\.(/|$)")
            continue()
        endif()

        file(REMOVE "${folder}/${name}")
        get_filename_component(subfolder "${name}" DIRECTORY)

        while(subfolder)
            file(GLOB left LIST_DIRECTORIES true "${folder}/${subfolder}/*")

            if(left)
                break()
            endif()

            file(REMOVE_RECURSE "${folder}/${subfolder}")
            get_filename_component(subfolder "${subfolder}" DIRECTORY)
        endwhile()
    endforeach()

    if(NOT names)
        file(REMOVE "${list}" "${folder}/${target}BesideAssets.cpp")
        return()
    endif()

    list(JOIN names "\n" lines)
    file(CONFIGURE OUTPUT "${list}" CONTENT "${lines}\n" @ONLY NEWLINE_STYLE LF)

    set(source "${folder}/${target}BesideAssets.cpp")
    file(CONFIGURE OUTPUT "${source}" CONTENT
"//Written by rfg_place_assets (RetroFuturaGUI/cmake/BesideAssets.cmake) on every configure.
#include \"AssetFiles.hpp\"

//Before main, so it's known when the platform starts
static const bool isExpected { RetroFuturaGUI::AssetFiles::ExpectBesideApp({ ._Name = \"@target@\", ._Identifier = \"@identifier@\", ._Version = \"@version@\" }) };
" @ONLY)
    target_sources("${target}" PRIVATE "${source}")

    add_custom_target("${target}Assets" ALL DEPENDS ${copies})
    add_dependencies("${target}" "${target}Assets")
endfunction()