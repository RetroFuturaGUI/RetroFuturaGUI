# Packs an Android app built with RetroFuturaGUI into a signed APK, without Gradle or Android Studio: the app's library and
# its asset folder, with the SDK's aapt2, the JDK's jar, zipalign and apksigner. Setup.md, section 7, installs them.
#
#   rfg_add_apk(<target> ASSETS <folder> [DEPENDS <targets>...] [LIBRARIES <files>...] IDENTIFIER <com.example.app>
#               LABEL <name> VERSION <1.2.3> [ORIENTATION <unspecified|portrait|landscape|sensor|...>])
#
# LIBRARIES are more .so files for lib/<ABI>/ next to the target's, such as a binding's host (AndroidHost.cmake). They may be
# made at build time by one of the DEPENDS targets.
#
# Adds <target>Apk, built with ALL, which writes <build folder>/<target>.apk, and <target>Run, which installs it on the
# device or emulator adb sees and starts it. Signed with the SDK's debug key (~/.android/debug.keystore, made if missing).
#
# The assets go in under assets/, with rfg_assets.txt listing them, since an APK's folders can't be listed at run time.
# RetroFuturaGUI's android_main unpacks what it lists (SingleScreen/AndroidMain.cpp).

set(RFG_ANDROID_TARGET_SDK "36" CACHE STRING "The Android SDK platform the APK targets and compiles its manifest against")

function(rfg_add_apk target)
    cmake_parse_arguments(PARSE_ARGV 1 APK "" "ASSETS;IDENTIFIER;LABEL;VERSION;ORIENTATION" "DEPENDS;LIBRARIES")

    if(NOT APK_ORIENTATION)
        set(APK_ORIENTATION "unspecified")
    endif()

    if(DEFINED ENV{ANDROID_HOME})
        set(sdk "$ENV{ANDROID_HOME}")
    elseif(DEFINED ENV{ANDROID_SDK_ROOT})
        set(sdk "$ENV{ANDROID_SDK_ROOT}")
    else()
        message(FATAL_ERROR "rfg_add_apk: ANDROID_HOME isn't set (Setup.md, section 7)")
    endif()

    # The newest build-tools installed
    file(GLOB buildToolsVersions LIST_DIRECTORIES true "${sdk}/build-tools/*")
    list(SORT buildToolsVersions COMPARE NATURAL ORDER DESCENDING)
    list(GET buildToolsVersions 0 buildTools)
    set(androidJar "${sdk}/platforms/android-${RFG_ANDROID_TARGET_SDK}/android.jar")

    if(NOT EXISTS "${buildTools}/aapt2" AND NOT EXISTS "${buildTools}/aapt2.exe")
        message(FATAL_ERROR "rfg_add_apk: no build-tools in ${sdk}/build-tools (Setup.md, section 7)")
    endif()

    if(NOT EXISTS "${androidJar}")
        message(FATAL_ERROR "rfg_add_apk: ${androidJar} is missing: install platforms/android-${RFG_ANDROID_TARGET_SDK} (Setup.md, section 7)")
    endif()

    # The version as a number that grows with it: 1.2.3 is 10203
    string(REGEX MATCHALL "[0-9]+" versionParts "${APK_VERSION}.0.0")
    list(GET versionParts 0 major)
    list(GET versionParts 1 minor)
    list(GET versionParts 2 patch)
    math(EXPR versionCode "${major} * 10000 + ${minor} * 100 + ${patch}")

    get_target_property(library "${target}" OUTPUT_NAME)

    if(NOT library)
        set(library "${target}")
    endif()

    set(RFG_APK_IDENTIFIER "${APK_IDENTIFIER}")
    set(RFG_APK_LABEL "${APK_LABEL}")
    set(RFG_APK_VERSION "${APK_VERSION}")
    set(RFG_APK_VERSION_CODE "${versionCode}")
    set(RFG_APK_LIBRARY "${library}")
    set(RFG_APK_ORIENTATION "${APK_ORIENTATION}")
    set(manifest "${CMAKE_BINARY_DIR}/apk/AndroidManifest.xml")
    configure_file("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/AndroidManifest.xml.in" "${manifest}" @ONLY)

    # Joined with |, since a ; would split the argument
    list(JOIN APK_LIBRARIES "|" moreLibraries)
    set(apk "${CMAKE_BINARY_DIR}/${target}.apk")
    add_custom_target("${target}Apk" ALL
        COMMAND "${CMAKE_COMMAND}"
            "-DBUILD_TOOLS=${buildTools}"
            "-DANDROID_JAR=${androidJar}"
            "-DMANIFEST=${manifest}"
            "-DASSETS=${APK_ASSETS}"
            "-DLIBRARY=$<TARGET_FILE:${target}>"
            "-DMORE_LIBRARIES=${moreLibraries}"
            "-DABI=${ANDROID_ABI}"
            "-DMIN_SDK=${ANDROID_NATIVE_API_LEVEL}"
            "-DTARGET_SDK=${RFG_ANDROID_TARGET_SDK}"
            "-DDEBUGGABLE=$<IF:$<CONFIG:Debug>,ON,OFF>"
            "-DWORK=${CMAKE_BINARY_DIR}/apk"
            "-DAPK=${apk}"
            -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/AndroidPackageStep.cmake"
        COMMENT "Packing ${target}.apk"
        VERBATIM
    )
    add_dependencies("${target}Apk" "${target}" ${APK_DEPENDS})

    set(adb "${sdk}/platform-tools/adb")
    add_custom_target("${target}Run"
        COMMAND "${adb}" install -r "${apk}"
        COMMAND "${adb}" shell am start -n "${APK_IDENTIFIER}/android.app.NativeActivity"
        COMMENT "Installing ${target}.apk and starting it (its log: adb logcat -s RetroFuturaGUI)"
        VERBATIM
    )
    add_dependencies("${target}Run" "${target}Apk")
endfunction()