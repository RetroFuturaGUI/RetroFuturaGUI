# RetroFuturaGUI for the GameCube, drawn with libogc's GX. Included by CMakeLists.txt in place of everything the desktop and
# Android need. The library moves over class by class: a class is listed here once its drawing has a Libogc.cpp file, and what
# the listed classes reach of the others is in source/Libogc/NotConverted.cpp

list(APPEND RetroFuturaGuiSources
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Animation/Motion.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Animation/Transition.cpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/source/Fonts/BitmapGlyphSource.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Fonts/FontManagerLibogc.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Fonts/FontManagerShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Fonts/TextLibogc.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Fonts/GlyphPulse.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Fonts/TextShared.cpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/source/Misc/BackgroundWork.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Misc/DoubleEncodedString.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Misc/FormulaGrid.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Misc/Math.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Misc/Matrix2Libogc.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Misc/Matrix3Libogc.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Misc/Matrix4Libogc.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Misc/Matrix4Shared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Misc/MeshLibogc.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Misc/MeshShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Misc/ResourceManagerLibogc.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Misc/ResourceManagerShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Misc/TextTypes.cpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/source/OpenGlHelpers/Projection.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/OpenGlHelpers/SvgTextureLibogc.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/OpenGlHelpers/SvgTextureShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/OpenGlHelpers/TextureSizesLibogc.cpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/source/Rectangles/ColorFieldLibogc.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Rectangles/ColorFieldShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Rectangles/FrameLibogc.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Rectangles/FrameShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Rectangles/GlowRectangleLibogc.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Rectangles/GlowRectangleShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Rectangles/InnerGlowRectangleLibogc.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Rectangles/InnerGlowRectangleShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Rectangles/IRectangleLibogc.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Rectangles/IRectangleShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Rectangles/PlaneLibogc.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Rectangles/PlaneShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Rectangles/ShadowRectangleLibogc.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Rectangles/ShadowRectangleShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Rectangles/WavePlaneLibogc.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Rectangles/WavePlaneShared.cpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/source/Scenes/Scene.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Scenes/SceneLoader.cpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/source/Shaders/DropShadow.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Shaders/FillStyleLibogc.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Shaders/FillStyleShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Shaders/Flash.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Shaders/FogStyle.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Shaders/FogStyleLibogc.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Shaders/Glow.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Shaders/InnerGlow.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Shaders/ShaderLibogc.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Shaders/ShaderShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Shaders/StateFillStyle.cpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/source/Styling/Flavor.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Styling/StyledPart.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Styling/StylingManager.cpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/source/Texture/ITextureLibogc.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Texture/ITextureShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Texture/StbImage.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Texture/TextureLibogc.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Texture/TextureShared.cpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Button/ButtonShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/CheckBox.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/ColorPicker.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/ColorPreview.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/ComboBox.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Containers/Carousel.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Containers/Environment.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Containers/ExtendedComboBox.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Containers/Lasagna.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Containers/Node.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Containers/Prefab.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Containers/RadioButtonGroup.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Containers/ScrollView.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Containers/Tab.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Histogram.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Image.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Interfaces/IClickable.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Interfaces/IDropDown.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Interfaces/IHierarchyNode.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Interfaces/IRangedMultiValue.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Interfaces/IRangedSingleValue.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Interfaces/IRangedValue.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Interfaces/ITab.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Interfaces/ITextBox.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Interfaces/ITypedText.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Interfaces/IWidget.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Knob.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Label/LabelShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Mechanisms/ControllerTyping.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Mechanisms/TextEditor.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Mechanisms/WidgetRegistry.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/ModelLibogc.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/ModelShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/MultilineTextBox.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/Background.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/Border.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/Box.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/Caret.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/ColorPickerIndicator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/DiagramAxis.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/DropDownList.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/Graph.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/Icon.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/IconButton.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/Indicator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/ItemTextStyle.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/IWidgetDecoration.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/ModelMesh.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/Outline.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/SelectedArea.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/WidgetText.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Parts/Wireframe.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/ProgressBar.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/RadioButton.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/SeparatorLine.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Slider.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/StringList.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Table/ITableTextProperties.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Table/ITableWidget.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Table/Table.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Table/TableCheckBox.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Table/TableColor.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Table/TableImage.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Table/TableScrollBars.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Table/TableStyles.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Table/TableText.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/TextBox.cpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Window/ScreenManager.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Window/SurfaceLibogc.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Window/TelevisionOutputLibogc.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Window/TelevisionOutputShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Window/WindowInput.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Window/WindowLayout.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Window/WindowLibogc.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Window/WindowScreens.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Window/WindowSelection.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Widgets/Window/WindowShared.cpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/source/MediaPlayback/AudioPlaybackLibogc.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/MediaPlayback/AudioPlaybackShared.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/MediaPlayback/AudioSpectrum.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/MediaPlayback/FourierTransformLibogc.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/MediaPlayback/Mp3Reader.cpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/source/Libogc/AssetFiles.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Libogc/AssetOwner.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Libogc/AssetStream.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Libogc/AudioMixer.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Libogc/CardFiles.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Libogc/DiscFiles.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Libogc/DiscFileTable.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Libogc/EmbeddedFiles.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Libogc/GxDraw.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Libogc/GxLayers.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Libogc/GxTextures.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Libogc/MixedSound.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Libogc/NotConverted.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Libogc/SampleConverter.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Libogc/ShapeMesh.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Libogc/StreamBuffer.cpp"
)

# The library's flavors and the prefabs made of the widgets above, which Roux generates. The prefabs left out use widgets
# the GameCube doesn't have yet. A prefab's code written by hand is compiled with it
set(RetroFuturaGuiPrefabs ColorSetup LabeledCheckBox ScrollTable SpinBox StepperSlider)

if(DEFINED RETROFUTURAGUI_GENERATED_DIR)
    file(GLOB RetroFuturaGuiGeneratedSources CONFIGURE_DEPENDS "${RETROFUTURAGUI_GENERATED_DIR}/Styles/*.cpp")
    list(APPEND RetroFuturaGuiSources ${RetroFuturaGuiGeneratedSources})

    foreach(prefab IN LISTS RetroFuturaGuiPrefabs)
        file(GLOB RetroFuturaGuiPrefabSources CONFIGURE_DEPENDS
            "${RETROFUTURAGUI_GENERATED_DIR}/Prefabs/${prefab}_prefab.cpp"
            "${CMAKE_CURRENT_SOURCE_DIR}/source/Prefabs/${prefab}/code/*.cpp"
        )
        list(APPEND RetroFuturaGuiSources ${RetroFuturaGuiPrefabSources})
    endforeach()

    file(GLOB RetroFuturaGuiPrefabCodeFolders CONFIGURE_DEPENDS LIST_DIRECTORIES true
        "${CMAKE_CURRENT_SOURCE_DIR}/source/Prefabs/*/code"
    )
endif()

add_library("RetroFuturaGUI" STATIC ${RetroFuturaGuiSources})
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/PlatformBridge")
target_link_libraries("RetroFuturaGUI" PUBLIC PlatformBridge)

# Reads the models Roux converted. An app that converts models itself sets the mode to Full before it adds RetroFuturaGUI
if(NOT DEFINED POLYGONOMICON_MODE)
    set(POLYGONOMICON_MODE "ReadOnly" CACHE STRING "What a project gets: Full or ReadOnly")
endif()

add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/Polygonomicon")
target_link_libraries("RetroFuturaGUI" PRIVATE Polygonomicon::Polygonomicon fat) # libfat reads SD cards
target_include_directories("RetroFuturaGUI" PUBLIC ${RetroFuturaGuiIncludeDirectories} "${CMAKE_CURRENT_SOURCE_DIR}/source/Libogc")

if(DEFINED RETROFUTURAGUI_GENERATED_DIR)
    target_include_directories("RetroFuturaGUI" PUBLIC
        "${RETROFUTURAGUI_GENERATED_DIR}/Prefabs"
        "${RETROFUTURAGUI_GENERATED_DIR}/Styles"
        ${RetroFuturaGuiPrefabCodeFolders}
    )
endif()

# What the GameCube goes without so far: scalable fonts, SVGs, Fishtank VR, and playing video with FFmpeg. Audio plays without it
target_compile_definitions("RetroFuturaGUI" PUBLIC
    RFG_SINGLE_SCREEN
    RFG_RENDERER_LIBOGC
    RETROFUTURAGUI_FREETYPE=0
    RETROFUTURAGUI_SVG=0
    RETROFUTURAGUI_MEDIA=0
    RETROFUTURAGUI_AUDIO=1
    RETROFUTURAGUI_FISHTANK_VR=0
    RETROFUTURAGUI_TRACKER_MODULES=0
    RETROFUTURAGUI_ROYALTY_FREE_CODECS_ONLY=1
)

# stb and miniaudio are one header each, so the console takes them from this computer's vcpkg. Copied into a folder of its own:
# vcpkg's holds the headers of this computer's libraries too, which would hide the console's
set(RetroFuturaGuiHeaderLibraries "${CMAKE_CURRENT_BINARY_DIR}/HeaderLibraries")

foreach(library IN ITEMS "stb/stb_image.h" "miniaudio/miniaudio.h")
    get_filename_component(port "${library}" DIRECTORY)
    get_filename_component(header "${library}" NAME)

    if(EXISTS "${RetroFuturaGuiHeaderLibraries}/${header}")
        continue()
    endif()

    if(NOT DEFINED ENV{VCPKG_ROOT})
        message(FATAL_ERROR "The GameCube build takes ${port}'s header from this computer's vcpkg, but VCPKG_ROOT isn't set")
    endif()

    file(TO_CMAKE_PATH "$ENV{VCPKG_ROOT}" RetroFuturaGuiVcpkgRoot)
    file(GLOB RetroFuturaGuiVcpkgHeaders "${RetroFuturaGuiVcpkgRoot}/installed/*/include")

    foreach(headers IN LISTS RetroFuturaGuiVcpkgHeaders)
        if(EXISTS "${headers}/${header}")
            file(COPY "${headers}/${header}" DESTINATION "${RetroFuturaGuiHeaderLibraries}")
            message(STATUS "${port} copied from: ${headers}")
            break()
        endif()
    endforeach()

    if(NOT EXISTS "${RetroFuturaGuiHeaderLibraries}/${header}")
        message(FATAL_ERROR "${port} isn't installed in ${RetroFuturaGuiVcpkgRoot}. Install it for this computer: vcpkg install ${port}")
    endif()
endforeach()

target_include_directories("RetroFuturaGUI" SYSTEM PUBLIC "${RetroFuturaGuiHeaderLibraries}")

# The console has 24 MB of memory, so what the program never reaches is left out
target_link_options("RetroFuturaGUI" INTERFACE "LINKER:--gc-sections")
