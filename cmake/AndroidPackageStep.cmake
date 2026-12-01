# The packing itself, run by <target>Apk (AndroidPackage.cmake) at build time with cmake -P, so it sees the files as they
# are then. Takes BUILD_TOOLS, ANDROID_JAR, MANIFEST, ASSETS, LIBRARY, MORE_LIBRARIES (joined with |), ABI, MIN_SDK,
# TARGET_SDK, DEBUGGABLE, WORK and APK.

if(CMAKE_HOST_WIN32)
    set(scriptSuffix ".bat")
    set(programSuffix ".exe")
else()
    set(scriptSuffix "")
    set(programSuffix "")
endif()

# The list of the assets, which android_main unpacks: a stamp that changes with every packing, so an updated app unpacks
# its files again, then one path a line
file(REMOVE "${ASSETS}/rfg_assets.txt")
file(GLOB_RECURSE assets LIST_DIRECTORIES false RELATIVE "${ASSETS}" "${ASSETS}/*")
list(SORT assets)
string(TIMESTAMP stamp "%Y%m%d%H%M%S" UTC)
list(JOIN assets "\n" assetLines)
file(WRITE "${ASSETS}/rfg_assets.txt" "${stamp}\n${assetLines}\n")

# The manifest and the assets
set(unsigned "${WORK}/unsigned.apk")
set(aligned "${WORK}/aligned.apk")
file(REMOVE "${unsigned}" "${aligned}")
set(debugFlag "")

if(DEBUGGABLE)
    set(debugFlag "--debug-mode")
endif()

execute_process(
    COMMAND "${BUILD_TOOLS}/aapt2${programSuffix}" link -o "${unsigned}" -I "${ANDROID_JAR}" --manifest "${MANIFEST}" -A "${ASSETS}"
        --min-sdk-version "${MIN_SDK}" --target-sdk-version "${TARGET_SDK}" ${debugFlag}
    COMMAND_ERROR_IS_FATAL ANY
)

# The libraries, at lib/<ABI>/ inside the APK. jar comes with the JDK the SDK tools need anyway; M keeps it from adding a
# manifest
set(libraryStage "${WORK}/lib-stage")
file(REMOVE_RECURSE "${libraryStage}")
string(REPLACE "|" ";" moreLibraries "${MORE_LIBRARIES}")
file(COPY "${LIBRARY}" ${moreLibraries} DESTINATION "${libraryStage}/lib/${ABI}")
execute_process(COMMAND jar uMf "${unsigned}" -C "${libraryStage}" lib COMMAND_ERROR_IS_FATAL ANY)

# Aligned, with the libraries on 16 KB pages, and signed with the debug key
execute_process(COMMAND "${BUILD_TOOLS}/zipalign${programSuffix}" -f -P 16 4 "${unsigned}" "${aligned}" COMMAND_ERROR_IS_FATAL ANY)

if(DEFINED ENV{HOME})
    set(home "$ENV{HOME}")
else()
    set(home "$ENV{USERPROFILE}")
endif()

set(keystore "${home}/.android/debug.keystore")

if(NOT EXISTS "${keystore}")
    file(MAKE_DIRECTORY "${home}/.android")
    execute_process(
        COMMAND keytool -genkeypair -keystore "${keystore}" -storepass android -alias androiddebugkey -keypass android
            -keyalg RSA -keysize 2048 -validity 10000 -dname "CN=Android Debug,O=Android,C=US"
        COMMAND_ERROR_IS_FATAL ANY
    )
endif()

execute_process(
    COMMAND "${BUILD_TOOLS}/apksigner${scriptSuffix}" sign --ks "${keystore}" --ks-pass pass:android --key-pass pass:android
        --out "${APK}" "${aligned}"
    COMMAND_ERROR_IS_FATAL ANY
)

file(REMOVE "${unsigned}" "${aligned}" "${APK}.idsig")
message(STATUS "Packed ${APK}")
