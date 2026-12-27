# Puts files into the program itself, for a console that starts one file and has no disc or card to read others from.
#
#   rfg_embed_assets(<target> [<folder or file> <its name in the program>]...)
#
#   rfg_embed_assets("MyApp" "${CMAKE_CURRENT_SOURCE_DIR}/Resources/Fonts/Bitmap/Title" "Assets/Fonts/Bitmap/Title")
#
# Each file in a folder, but none in its subfolders, opens under the folder's name in the program, as it would next to the
# program on the desktop: "Assets/Fonts/Bitmap/Title/Title.txt". RetroFuturaGUI finds them there once PlatformInit ran
# (Libogc/EmbeddedFiles.hpp). A .bechaml file stays out, since only Roux reads it. A file named alone opens under exactly
# the name given, such as a picture converted for the console, which keeps the name of the one it was made from

function(rfg_embed_assets target)
    set(declarations "")
    set(entries "")
    set(embedded "")
    set(assets ${ARGN})
    set(count 0)

    while(assets)
        list(LENGTH assets remaining)

        if(remaining LESS 2)
            message(FATAL_ERROR "rfg_embed_assets: ${assets} has no name in the program")
        endif()

        list(POP_FRONT assets asset name)

        if(IS_DIRECTORY "${asset}")
            file(GLOB files CONFIGURE_DEPENDS LIST_DIRECTORIES false "${asset}/*")
        elseif(EXISTS "${asset}")
            set(files "${asset}")
        else()
            message(FATAL_ERROR "rfg_embed_assets: there is no ${asset}")
        endif()

        foreach(file IN LISTS files)
            if(file MATCHES "\\.bechaml$")
                continue()
            endif()

            set(fileName "${name}")

            if(IS_DIRECTORY "${asset}")
                get_filename_component(fileName "${file}" NAME)
                set(fileName "${name}/${fileName}")
            endif()

            string(APPEND declarations
"asm(R\"asset(
    .section .rodata.rfgAsset${count}, \"a\"
    .balign 32
    .global rfgAsset${count}
rfgAsset${count}:
    .incbin \"${file}\"
    .global rfgAsset${count}End
rfgAsset${count}End:
    .previous
)asset\");
extern \"C\" const u8 rfgAsset${count}[], rfgAsset${count}End[];

")
            string(APPEND entries "    { ._Name = R\"asset(${fileName})asset\", ._Start = rfgAsset${count}, ._End = rfgAsset${count}End },\n")
            list(APPEND embedded "${file}")
            math(EXPR count "${count} + 1")
        endforeach()
    endwhile()

    if(0 EQUAL count)
        return()
    endif()

    set(source "${CMAKE_CURRENT_BINARY_DIR}/${target}EmbeddedAssets.cpp")
    file(CONFIGURE OUTPUT "${source}" CONTENT
"//Written by rfg_embed_assets (RetroFuturaGUI/cmake/EmbedAssets.cmake) on every configure.
#include \"EmbeddedFiles.hpp\"

@declarations@static const RetroFuturaGUI::EmbeddedFile files[]
{
@entries@};

//Before main, so the files are there when PlatformInit makes them readable
static const bool isAdded { RetroFuturaGUI::EmbeddedFiles::Add(files) };
" @ONLY)

    # The assembler reads the files, which the compiler doesn't tell the build about
    set_source_files_properties("${source}" PROPERTIES OBJECT_DEPENDS "${embedded}")
    target_sources("${target}" PRIVATE "${source}")
endfunction()
