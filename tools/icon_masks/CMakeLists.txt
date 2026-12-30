# Builds MakeIconMask on this computer, apart from the library:
#
#   cmake -S tools/icon_masks -B <build folder> -DCMAKE_TOOLCHAIN_FILE=<vcpkg>/scripts/buildsystems/vcpkg.cmake
#   cmake --build <build folder> --config Release
#
# Run from RetroFuturaGUI's folder whenever an icon changes. These are all of them:
#
#   MakeIconMask Resources/Images/checkmark.svg source/Libogc/Icons/checkmark.gx 64
#   MakeIconMask Resources/Images/DropDownArrow.svg source/Libogc/Icons/DropDownArrow.gx 64
#   MakeIconMask Resources/Images/CloseIcon.svg source/Libogc/Icons/CloseIcon.gx 32
#   MakeIconMask Resources/Images/ScrollArrow.svg source/Libogc/Icons/ScrollArrow.gx 32
cmake_minimum_required(VERSION 3.25)
project(MakeIconMask LANGUAGES CXX)
find_package(lunasvg CONFIG REQUIRED)
add_executable(MakeIconMask MakeIconMask.cpp)
target_compile_features(MakeIconMask PRIVATE cxx_std_23)
target_link_libraries(MakeIconMask PRIVATE lunasvg::lunasvg)