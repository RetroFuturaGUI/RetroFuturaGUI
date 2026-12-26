# Builds the apploader a GameCube disc needs, the small program that loads the app from the disc.
#
#   rfg_add_apploader(<target>)
#
#   rfg_add_apploader("MyApp")
#
# Writes Apploader.img into the build folder whenever the target is built. It is the same for every app, and goes to 0x2440
# of the disc as it is, its header included. The compiler is called directly, since the app's own flags, its build type and
# libogc's start code have no place in it

set(RFG_APPLOADER_FOLDER "${CMAKE_CURRENT_LIST_DIR}/../source/Libogc/Apploader")

function(rfg_add_apploader target)
    if(NOT TARGET rfgApploader)
        get_filename_component(folder "${RFG_APPLOADER_FOLDER}" ABSOLUTE)
        set(program "${CMAKE_CURRENT_BINARY_DIR}/Apploader.elf")
        set(image "${CMAKE_CURRENT_BINARY_DIR}/Apploader.img")

        # No small data: its registers (r2, r13) still belong to the console's own program while this runs
        add_custom_command(
            OUTPUT "${image}"
            BYPRODUCTS "${program}"
            COMMAND "${CMAKE_CXX_COMPILER}" -x c -std=c17 -Os -Wall -Wextra -Werror -mcpu=750 -msoft-float -msdata=none -ffreestanding
                -nostdlib -nostartfiles -Wl,--build-id=none "-Wl,-T,${folder}/Apploader.ld" -o "${program}" "${folder}/Apploader.c"
            COMMAND "${CMAKE_OBJCOPY}" -O binary "${program}" "${image}"
            DEPENDS "${folder}/Apploader.c" "${folder}/Apploader.ld"
            COMMENT "Building the disc's apploader"
            VERBATIM
        )
        add_custom_target(rfgApploader DEPENDS "${image}")
    endif()

    add_dependencies("${target}" rfgApploader)
endfunction()
