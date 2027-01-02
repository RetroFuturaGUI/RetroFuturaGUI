cmake_minimum_required(VERSION 3.16)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED True)
project("RetroFuturaGUI" VERSION 0.1.0)

message(STATUS "RetroFuturaGUI CMake Configuration")
message(STATUS "RetroFuturaGUI Version: ${PROJECT_VERSION}")
message(STATUS "Host OS: ${CMAKE_SYSTEM_NAME}")
message(STATUS "Host Processor: ${CMAKE_SYSTEM_PROCESSOR}")
message(STATUS "Host OS Version: ${CMAKE_SYSTEM_VERSION}")
message(STATUS "Target Platform: ${TARGETPLATFORM}")

configure_file("${CMAKE_CURRENT_SOURCE_DIR}/source/config.hpp.in" "${CMAKE_CURRENT_SOURCE_DIR}/source/config.hpp" @ONLY)
message(STATUS "Configured file: ${CMAKE_CURRENT_SOURCE_DIR}/source/config.hpp")

# The two axes a platform differs on. A header stays where it is and its shared .cpp next to it; what differs per platform
# lies in a folder next to them named after the variant, and every .cpp in such a folder anywhere under source/ is compiled
# for the variant chosen here:
# - RFG_WINDOW_MODEL: MultiWindow (desktop: native windows through GLFW) or SingleScreen (Android: the one screen, through EGL.
#   GameCube: the TV)
# - RFG_RENDERER: OpenGL (desktop GL 3.3 core, loaded through glad), OpenGL_ES (GLES 3.0) or libogc (GameCube: GX)
string(TOLOWER "${TARGETPLATFORM}" TARGETPLATFORM_LOWER)

if(NOT DEFINED RFG_WINDOW_MODEL)
    if(TARGETPLATFORM_LOWER MATCHES "android|gamecube")
        set(RFG_WINDOW_MODEL "SingleScreen")
    else()
        set(RFG_WINDOW_MODEL "MultiWindow")
    endif()
endif()

if(NOT DEFINED RFG_RENDERER)
    if(TARGETPLATFORM_LOWER MATCHES "android")
        set(RFG_RENDERER "OpenGL_ES")
    elseif(TARGETPLATFORM_LOWER MATCHES "gamecube")
        set(RFG_RENDERER "libogc")
    else()
        set(RFG_RENDERER "OpenGL")
    endif()
endif()

message(STATUS "RetroFuturaGUI window model: ${RFG_WINDOW_MODEL}, renderer: ${RFG_RENDERER}")

# Every folder holding headers, so they're included by their names
set(RetroFuturaGuiIncludeDirectories
    "${CMAKE_CURRENT_SOURCE_DIR}/source"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Animation"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Borders"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Fonts"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/MediaPlayback"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Misc"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Scenes"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Styling"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Button"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Containers"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Interfaces"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Label"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Mechanisms"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Table"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Window"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Window/Dialog"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Window/Dialog/FileExplorer"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Prefabs"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/OpenGlHelpers"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/OpenGlHelpers/${RFG_RENDERER}"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Rectangles"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Shaders"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Svg"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Texture"
)

# The GameCube takes a part of the library and none of vcpkg's libraries
if(RFG_RENDERER STREQUAL "libogc")
    include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/Libogc.cmake")
    return()
endif()

if(DEFINED ENV{VCPKG_ROOT})
    message(STATUS "VCPKG_ROOT is set to: $ENV{VCPKG_ROOT}")
else()
    message(FATAL_ERROR "VCPKG is not installed or VCPKG_ROOT environment variable is not set. Please install VCPKG and/or set the VCPKG_ROOT environment variable.")
endif()

set(RetroFuturaGuiSources)

list(APPEND RetroFuturaGuiSources
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Animation/Transition.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Animation/Motion.cpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/source/Fonts/FontManagerShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Fonts/FreeTypeGlyphSource.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Fonts/ColorGlyphPainter.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Fonts/BitmapGlyphSource.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Fonts/GlyphPulse.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Fonts/TextShared.cpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/source/MediaPlayback/AudioDecodeThread.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/MediaPlayback/AudioMetadataReader.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/MediaPlayback/AudioPlaybackMiniaudio.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/MediaPlayback/AudioPlaybackShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/MediaPlayback/AudioSpectrum.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/MediaPlayback/AudioStream.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/MediaPlayback/AudioTrack.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/MediaPlayback/Decoder.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/MediaPlayback/FourierTransformFfmpeg.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/MediaPlayback/HcaCipher.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/MediaPlayback/MediaFrame.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/MediaPlayback/MediaSource.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/MediaPlayback/IsolatedDecoder.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/MediaPlayback/MediaPreview.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/MediaPlayback/MediaPreviewProtocol.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/MediaPlayback/MiniaudioImpl.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/MediaPlayback/ModuleSource.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/MediaPlayback/Mp3Reader.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/MediaPlayback/Packet.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/MediaPlayback/PacketQueue.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/MediaPlayback/Resampler.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/MediaPlayback/RingBufferSource.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/MediaPlayback/VideoDecodeThread.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/MediaPlayback/VideoFrameQueue.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/MediaPlayback/VideoMetadata.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/MediaPlayback/VideoPlayback.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/MediaPlayback/VideoStill.cpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/source/Misc/BackgroundWork.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Misc/ContextMenu.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Misc/DoubleEncodedString.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Misc/FormulaGrid.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Misc/Math.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Misc/Matrix4Shared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Misc/MeshShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Misc/Polyline.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Misc/Polyline3d.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Misc/ResourceManagerShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Misc/TextTypes.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Misc/Tooltip.cpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/source/OpenGlHelpers/ContextObjects.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/OpenGlHelpers/Projection.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/OpenGlHelpers/ScissorClip.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/OpenGlHelpers/SvgTextureOpenGL.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/OpenGlHelpers/SvgTextureShared.cpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/source/Rectangles/ColorFieldShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Rectangles/FrameShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Rectangles/ShadowRectangleShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Rectangles/GlowRectangleShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Rectangles/InnerGlowRectangleShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Rectangles/IRectangleShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Rectangles/PlaneShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Rectangles/ShapeCut.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Rectangles/WavePlaneOpenGL.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Rectangles/WavePlaneShared.cpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/source/Scenes/Scene.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Scenes/SceneLoader.cpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/source/Shaders/FillStyleShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Shaders/FogStyle.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Shaders/DropShadow.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Shaders/Flash.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Shaders/Glow.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Shaders/InnerGlow.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Shaders/StateFillStyle.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Shaders/ShaderShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Shaders/ShaderManager.cpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/source/Svg/SvgMeshBuilder.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Svg/SvgReader.cpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/source/Texture/ITextureShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Texture/StbImage.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Texture/TextureShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Texture/VideoTexture.cpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Button/ButtonShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/CheckBox.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/ColorPicker.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/ColorPreview.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/ComboBox.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/EnvironmentView.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Histogram.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Image.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Label/LabelShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Line3dGraph.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Surface3dGraph.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/LineDiagram.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/ModelShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/MultilineTextBox.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/ProgressBar.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/RadioButton.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/SeparatorLine.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Slider.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Knob.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/StringList.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/SvgImage.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/TextBox.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Video.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/WindowTab.cpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Containers/Carousel.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Containers/Environment.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Containers/ExtendedComboBox.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Containers/Lasagna.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Containers/MenuBar.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Containers/GraphHolder.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Containers/Node.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Containers/Prefab.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Containers/RadioButtonGroup.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Containers/ScrollView.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Containers/Tab.cpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Interfaces/I3dGraph.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Interfaces/IDropDown.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Interfaces/ITab.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Interfaces/IHierarchyNode.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Interfaces/IRangedMultiValue.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Interfaces/IRangedSingleValue.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Interfaces/IRangedValue.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Interfaces/ITextBox.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Mechanisms/ControllerTyping.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Mechanisms/TextEditor.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Mechanisms/WidgetRegistry.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Styling/Flavor.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Styling/StylingManager.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Styling/StyledPart.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Interfaces/ITypedText.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Interfaces/IWidget.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Interfaces/IClickable.cpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/IWidgetDecoration.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/Background.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/Border.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/WidgetText.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/Outline.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/Wireframe.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/ModelMesh.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/Caret.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/SelectedArea.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/Indicator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/Graph.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/Icon.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/DropDownList.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/Box.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/ItemTextStyle.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/ColorPickerIndicator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/IconButton.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/HoverText.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/LineLabels.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/ColorMap.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/GridLines.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/Displacement.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/Pulse.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/DiagramAxis.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/PointMarker.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Table/TableStyles.cpp"
    
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Table/ITableTextProperties.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Table/ITableWidget.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Table/Table.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Table/TableScrollBars.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Table/TableCheckBox.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Table/TableColor.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Table/TableImage.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Table/TableText.cpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Window/WindowShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Window/WindowDockDrag.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Window/WindowDocking.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Window/WindowInput.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Window/WindowLayout.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Window/WindowLayoutFile.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Window/WindowScreens.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Window/WindowSelection.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Window/ScreenManager.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Window/WindowPopups.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Window/WindowTabs.cpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Window/Dialog/IPopup.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Window/Dialog/DialogKit.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Window/Dialog/MessagePopup.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Window/Dialog/ValuePopup.cpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Window/Dialog/FileExplorer/FileExplorer.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Window/Dialog/FileExplorer/FileExplorerPrompts.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Window/Dialog/FileExplorer/FilePreview.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Window/Dialog/FileExplorer/FileTransfer.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Window/Dialog/FileExplorer/FileUndoHistory.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Window/Dialog/FileExplorer/ThumbnailCache.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Window/Dialog/FileExplorer/StillCache.cpp"
)

# Fishtank VR: A scene's <FishtankVR>, the head tracker, the desk and its screen settings popup. Off
# leaves source/FishtankVR/ out of the build and its folder off the include path, so nothing can use it. What it builds on
# stays: ScreenManager, companion windows, the Wii Remote, an Environment's eye offset and LookAt
option(RETROFUTURAGUI_FISHTANK_VR "Build Fishtank VR: an Environment seen from where a head-worn Wii Remote puts the viewer's eyes" ON)

if(RETROFUTURAGUI_FISHTANK_VR)
    list(APPEND RetroFuturaGuiSources
        "${CMAKE_CURRENT_SOURCE_DIR}/source/FishtankVR/DeskLayout.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/source/FishtankVR/DeskPlacement.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/source/FishtankVR/FishtankScreen.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/source/FishtankVR/FishtankSettings.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/source/FishtankVR/FishtankVR.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/source/FishtankVR/HeadTracker.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/source/FishtankVR/ScreenBadge.cpp"
    )
endif()

if(DEFINED DYNLIB_MODE AND DYNLIB_MODE)
    list(APPEND RetroFuturaGuiSources
        "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Mechanisms/DynamicLibWidgetManager.cpp"
    )
endif()

# What Roux generates from the library's .bechaml files: the predefined prefabs (source/Prefabs/<Name>/<Name>.bechaml) and
# the library's own flavors and Aesthetics (source/Flavors/, source/Aesthetics/), with RegisterStyles in
# RetroFuturaGuiStyles.cpp. Roux writes that code into the project, never into RetroFuturaGUI, and the project names its
# folder in RETROFUTURAGUI_GENERATED_DIR. The prefabs' code written by hand (source/Prefabs/<Name>/code/) derives from it,
# so it's compiled with it. Without the folder the library is built without its prefabs and styles. Globbed, so a new
# prefab needs no change here
if(DEFINED RETROFUTURAGUI_GENERATED_DIR)
    file(GLOB RetroFuturaGuiGeneratedSources CONFIGURE_DEPENDS
        "${RETROFUTURAGUI_GENERATED_DIR}/Prefabs/*.cpp"
        "${RETROFUTURAGUI_GENERATED_DIR}/Styles/*.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/source/Prefabs/*/code/*.cpp"
    )
    file(GLOB RetroFuturaGuiPrefabCodeFolders CONFIGURE_DEPENDS LIST_DIRECTORIES true
        "${CMAKE_CURRENT_SOURCE_DIR}/source/Prefabs/*/code"
    )
    list(APPEND RetroFuturaGuiSources ${RetroFuturaGuiGeneratedSources})
endif()

file(GLOB_RECURSE RetroFuturaGuiVariantSources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/source/*.cpp")
list(FILTER RetroFuturaGuiVariantSources INCLUDE REGEX "/(${RFG_WINDOW_MODEL}|${RFG_RENDERER})/[^/]+\\.cpp$")
list(APPEND RetroFuturaGuiSources ${RetroFuturaGuiVariantSources})

# What's the same for both OpenGL renderers but not for libogc: the matrices, on glm or on libogc's gu functions, and the
# drawing of what is split into Shared.cpp, OpenGL.cpp and Libogc.cpp files
list(APPEND RetroFuturaGuiSources
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Fonts/FontManagerOpenGL.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Fonts/TextOpenGL.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Misc/Matrix2OpenGL.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Misc/Matrix3OpenGL.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Misc/Matrix4OpenGL.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Misc/MeshOpenGL.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Misc/ResourceManagerOpenGL.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/OpenGlHelpers/TextureSizesOpenGL.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Rectangles/ColorFieldOpenGL.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Rectangles/IRectangleOpenGL.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Rectangles/FrameOpenGL.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Rectangles/GlowRectangleOpenGL.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Rectangles/InnerGlowRectangleOpenGL.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Rectangles/ShadowRectangleOpenGL.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Rectangles/PlaneOpenGL.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Shaders/FillStyleOpenGL.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Shaders/ShaderOpenGL.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Texture/ITextureOpenGL.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Texture/TextureOpenGL.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/ModelOpenGL.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Window/TelevisionOutputOpenGL.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Window/TelevisionOutputShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Window/WindowOpenGL.cpp"
)

add_library("RetroFuturaGUI" STATIC "${RetroFuturaGuiSources}")
target_compile_options("RetroFuturaGUI" PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>) #ControllerTyping.cpp holds letters beyond ASCII

if(RFG_WINDOW_MODEL STREQUAL "MultiWindow")
    target_compile_definitions("RetroFuturaGUI" PUBLIC RFG_MULTI_WINDOW)
elseif(RFG_WINDOW_MODEL STREQUAL "SingleScreen")
    target_compile_definitions("RetroFuturaGUI" PUBLIC RFG_SINGLE_SCREEN)
else()
    message(FATAL_ERROR "RFG_WINDOW_MODEL is ${RFG_WINDOW_MODEL}: MultiWindow or SingleScreen")
endif()

if(RFG_RENDERER STREQUAL "OpenGL")
    target_compile_definitions("RetroFuturaGUI" PUBLIC RFG_RENDERER_OPENGL)
elseif(RFG_RENDERER STREQUAL "OpenGL_ES")
    target_compile_definitions("RetroFuturaGUI" PUBLIC RFG_RENDERER_OPENGL_ES)
else()
    message(FATAL_ERROR "RFG_RENDERER is ${RFG_RENDERER}: OpenGL, OpenGL_ES or libogc")
endif()
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/PlatformBridge")

if(DEFINED RETROFUTURAGUI_GENERATED_DIR)
    target_include_directories("RetroFuturaGUI" PUBLIC
        "${RETROFUTURAGUI_GENERATED_DIR}/Prefabs"
        "${RETROFUTURAGUI_GENERATED_DIR}/Styles"
        ${RetroFuturaGuiPrefabCodeFolders}
    )
endif()


target_include_directories("RetroFuturaGUI" PUBLIC ${RetroFuturaGuiIncludeDirectories})

if(TARGETPLATFORM STREQUAL "x64-osx")
    message(FATAL_ERROR "macOS not yet supported")
endif()

# Desktop GL and its loader, for the OpenGL renderer
if(RFG_RENDERER STREQUAL "OpenGL")
    find_package(OpenGL REQUIRED)
    find_package(glad CONFIG REQUIRED)
    target_link_libraries("RetroFuturaGUI" PUBLIC OpenGL::GL glad::glad)
endif()

# GLFW opens the native windows of the MultiWindow model
if(RFG_WINDOW_MODEL STREQUAL "MultiWindow")
    find_package(glfw3 CONFIG REQUIRED)
    target_link_libraries("RetroFuturaGUI" PRIVATE glfw)
endif()

# GLES 3 from the system, for the OpenGL_ES renderer
if(RFG_RENDERER STREQUAL "OpenGL_ES")
    target_link_libraries("RetroFuturaGUI" PUBLIC GLESv3)
endif()

# Android: the NDK's glue between NativeActivity and android_main (SingleScreen/AndroidMain.cpp), EGL for the screen. Nothing
# in the app names android_main or the glue's ANativeActivity_onCreate, which the system calls, so the linker is told to keep both
if(ANDROID)
    add_library("RetroFuturaGuiAndroidGlue" STATIC "${ANDROID_NDK}/sources/android/native_app_glue/android_native_app_glue.c")
    target_include_directories("RetroFuturaGuiAndroidGlue" PUBLIC "${ANDROID_NDK}/sources/android/native_app_glue")
    target_compile_options("RetroFuturaGuiAndroidGlue" PRIVATE -w) #the NDK's code, not held to the project's warnings
    target_link_libraries("RetroFuturaGUI" PUBLIC "RetroFuturaGuiAndroidGlue" EGL android log)
    target_link_options("RetroFuturaGUI" INTERFACE "-Wl,--undefined=ANativeActivity_onCreate" "-Wl,--undefined=android_main")
endif()

# Check for gml installation
find_package(glm CONFIG REQUIRED)
if(glm_FOUND)
    message(STATUS "glm is installed and found")
else()
    message(FATAL_ERROR "glm is not found. Please install glm via VCPKG.")
endif()

# Check for Freetype installation
find_package(Freetype CONFIG REQUIRED)
if(TARGET Freetype::Freetype)
    message(STATUS "Freetype is installed and found")
else()
    message(FATAL_ERROR "Freetype is not found. Please install Freetype via VCPKG.")
endif()

# Check for HarfBuzz installation: shapes text with the FreeType fonts (MIT licensed)
find_package(harfbuzz CONFIG REQUIRED)
if(TARGET harfbuzz::harfbuzz)
    message(STATUS "HarfBuzz is installed and found")
else()
    message(FATAL_ERROR "HarfBuzz is not found. Please install harfbuzz via VCPKG.")
endif()

# Check for SheenBidi installation: splits right-to-left and left-to-right text into runs (Apache 2.0 licensed)
find_package(SheenBidi CONFIG REQUIRED)
if(TARGET SheenBidi::SheenBidi)
    message(STATUS "SheenBidi is installed and found")
else()
    message(FATAL_ERROR "SheenBidi is not found. Please install sheenbidi via VCPKG.")
endif()

# Check for Stb installation
find_package(Stb REQUIRED COMPONENTS stb_image)
if(Stb_FOUND)
    message(STATUS "Stb is installed and found: ${Stb_DIR}")
    target_include_directories("RetroFuturaGUI" PUBLIC ${Stb_INCLUDE_DIRS})
else()
    message(FATAL_ERROR "Stb is not found. Please install Stb via VCPKG.")
endif()

# Check for Assimp installation
find_package(assimp CONFIG REQUIRED)
if(TARGET assimp::assimp)
    message(STATUS "Assimp is installed and found")
else()
    message(FATAL_ERROR "Assimp is not found. Please install Assimp via VCPKG.")
endif()

# check for lunasvg
find_package(lunasvg CONFIG REQUIRED)
if(TARGET lunasvg::lunasvg)
    message(STATUS "lunasvg is installed and found")
else()
    message(FATAL_ERROR "lunasvg is not found. Please install lunasvg via VCPKG.")
endif()

# check for Clipper2 and earcut, which turn SVG shapes into triangles
find_package(Clipper2 CONFIG REQUIRED)
find_package(earcut_hpp CONFIG REQUIRED)
if(TARGET Clipper2::Clipper2 AND TARGET earcut_hpp::earcut_hpp)
    message(STATUS "Clipper2 and earcut are installed and found")
else()
    message(FATAL_ERROR "Clipper2 or earcut is not found. Please install clipper2 and earcut-hpp via VCPKG.")
endif()

# check for ffmpeg
find_package(FFMPEG REQUIRED)
if(FFMPEG_FOUND)
    message(STATUS "FFMPEG is installed and found")
else()
    message(FATAL_ERROR "FFMPEG is not found. Please install FFMPEG via VCPKG.")
endif()

# check for miniaudio
find_path(MINIAUDIO_INCLUDE_DIRS "miniaudio.h")
if(MINIAUDIO_INCLUDE_DIRS)
    message(STATUS "miniaudio is installed and found")
else()
    message(FATAL_ERROR "miniaudio is not found. Please install miniaudio via VCPKG.")
endif()

target_include_directories("RetroFuturaGUI" PUBLIC ${FFMPEG_INCLUDE_DIRS})
target_link_directories("RetroFuturaGUI" PUBLIC ${FFMPEG_LIBRARY_DIRS})
target_include_directories("RetroFuturaGUI" PUBLIC ${MINIAUDIO_INCLUDE_DIRS})

target_link_libraries("RetroFuturaGUI" PUBLIC
    Freetype::Freetype
    harfbuzz::harfbuzz
    SheenBidi::SheenBidi
    glm::glm-header-only
    assimp::assimp
    lunasvg::lunasvg
    ${FFMPEG_LIBRARIES}
    PlatformBridge
)

# Fonts of any size through FreeType, shaped by HarfBuzz and SheenBidi, SVGs through lunasvg, and audio and video through
# FFmpeg and miniaudio. The GameCube has none of them (cmake/Libogc.cmake). It shows bitmap fonts and plays MP3s only
target_compile_definitions("RetroFuturaGUI" PUBLIC RETROFUTURAGUI_FREETYPE=1 RETROFUTURAGUI_SVG=1 RETROFUTURAGUI_MEDIA=1 RETROFUTURAGUI_AUDIO=1)

# FFmpeg's x86 assembly reaches its own tables by PC-relative addresses, which a shared library allows only when its
# references to its own symbols bind inside it: -Bsymbolic, as FFmpeg links its own shared libraries. Without it, a
# binding's library (DYNLIB_MODE) can't take vcpkg's static FFmpeg on Linux. Only a shared library that links this gets it
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND NOT ANDROID)
    target_link_options("RetroFuturaGUI" INTERFACE "$<$<STREQUAL:$<TARGET_PROPERTY:TYPE>,SHARED_LIBRARY>:LINKER:-Bsymbolic>")
endif()

# Only SvgMeshBuilder.cpp includes their headers.
target_link_libraries("RetroFuturaGUI" PRIVATE Clipper2::Clipper2 earcut_hpp::earcut_hpp)

if(TARGETPLATFORM_LOWER STREQUAL "x64-linux")
    target_compile_definitions("RetroFuturaGUI" PUBLIC TARGET_PLATFORM_LINUX)
elseif(TARGETPLATFORM_LOWER STREQUAL "x64-windows")
    #NOMINMAX: windows.h, which PlatformBridge's headers bring along, would otherwise define min and max as macros
    target_compile_definitions("RetroFuturaGUI" PUBLIC TARGET_PLATFORM_WINDOWS NOMINMAX)
elseif(ANDROID)
    target_compile_definitions("RetroFuturaGUI" PUBLIC TARGET_PLATFORM_ANDROID)
endif()

# Decode royalty-free codecs only (DecodingPolicy.hpp's FreeCodecs): on by default, for a build that may ship commercially.
# Off, FFmpeg decodes every codec its build has, H.264, HEVC and AAC among them, for personal or non-commercial, or licensed commercial use.
option(RETROFUTURAGUI_ROYALTY_FREE_CODECS_ONLY "Decode royalty-free codecs only. Whoever ships a build with this off takes on the licences of the codecs it decodes (H.264, HEVC, AAC, ...)" ON)

if(RETROFUTURAGUI_ROYALTY_FREE_CODECS_ONLY)
    target_compile_definitions("RetroFuturaGUI" PUBLIC RETROFUTURAGUI_ROYALTY_FREE_CODECS_ONLY=1)
else()
    target_compile_definitions("RetroFuturaGUI" PUBLIC RETROFUTURAGUI_ROYALTY_FREE_CODECS_ONLY=0)
    message(WARNING "RETROFUTURAGUI_ROYALTY_FREE_CODECS_ONLY is off: this build decodes every codec FFmpeg has, H.264, HEVC and AAC among them. Shipping it means taking on those codecs' patent licences - keep it to personal or non-commercial use")
endif()

# Tracker modules (MOD, XM, S3M, IT and about 60 more) through libopenmpt (BSD), which brings mpg123 (LGPL 2.1, linked
# dynamically), libvorbis, libogg and zlib along for the samples some modules compress. Off leaves all of them out.
option(RETROFUTURAGUI_TRACKER_MODULES "Play tracker modules (MOD, XM, S3M, IT, ...) through libopenmpt" ON)

if(RETROFUTURAGUI_TRACKER_MODULES)
    find_package(libopenmpt CONFIG REQUIRED)
    target_link_libraries("RetroFuturaGUI" PRIVATE libopenmpt::libopenmpt)
    target_compile_definitions("RetroFuturaGUI" PUBLIC RETROFUTURAGUI_TRACKER_MODULES=1)
else()
    target_compile_definitions("RetroFuturaGUI" PUBLIC RETROFUTURAGUI_TRACKER_MODULES=0)
endif()

# Fishtank VR's headers, by the option declared with its sources. RETROFUTURAGUI_FISHTANK_VR=0 leaves its part out of
# Scene, so a scene calling GetFishtankVR doesn't compile
if(RETROFUTURAGUI_FISHTANK_VR)
    target_include_directories("RetroFuturaGUI" PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/source/FishtankVR")
    target_compile_definitions("RetroFuturaGUI" PUBLIC RETROFUTURAGUI_FISHTANK_VR=1)
else()
    target_compile_definitions("RetroFuturaGUI" PUBLIC RETROFUTURAGUI_FISHTANK_VR=0)
endif()

# Fuzzing (MSVC): the library is built with AddressSanitizer and libFuzzer's coverage counters, and tools/fuzz adds the fuzz
# targets. Such a library links into the fuzz targets only, so a fuzzing build folder builds just them (tools/fuzz/README.md).
option(RETROFUTURAGUI_FUZZING "Build RetroFuturaGUI instrumented for fuzzing, with the fuzz targets in tools/fuzz (MSVC)" OFF)

if(RETROFUTURAGUI_FUZZING)
    if(NOT MSVC)
        message(FATAL_ERROR "RETROFUTURAGUI_FUZZING uses MSVC's /fsanitize=address,fuzzer")
    endif()

    # The runtime checks and incremental linking don't go together with AddressSanitizer
    string(REPLACE "/RTC1" "" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
    target_compile_options("RetroFuturaGUI" PRIVATE /fsanitize=address /fsanitize-coverage=inline-8bit-counters /fsanitize-coverage=edge /fsanitize-coverage=trace-cmp)
    # Clipper2 hands std::vectors across its interface, built without AddressSanitizer, so the linker refuses vectors and strings
    # annotated for it on this side.
    target_compile_definitions("RetroFuturaGUI" PUBLIC _DISABLE_VECTOR_ANNOTATION _DISABLE_STRING_ANNOTATION)
    add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/tools/fuzz")
elseif(NOT ANDROID)
    # The decoder helper: the file explorer's previews and thumbnails are decoded in a process of their own (IsolatedDecoder),
    # so a malicious or broken file takes only the helper down. Built into the top build folder, beside the program and
    # library that use RetroFuturaGUI, where IsolatedDecoder looks for it.
    add_executable("RetroFuturaGUIDecoder" "${CMAKE_CURRENT_SOURCE_DIR}/source/DecoderHelper/RetroFuturaGUIDecoder.cpp")
    target_link_libraries("RetroFuturaGUIDecoder" PRIVATE "RetroFuturaGUI")
    set_target_properties("RetroFuturaGUIDecoder" PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
endif()
