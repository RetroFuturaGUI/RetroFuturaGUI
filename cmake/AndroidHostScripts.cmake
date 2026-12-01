# Copies a Python host's scripts into the APK's assets, run by AndroidHost.cmake at build time with cmake -P so a new
# script arrives without configuring again. Takes SOURCE (the host's folder), DESTINATION and BINDING (RetroFuturaGUI's
# RetroFuturaGuiBinding.py, copied over the host's own copy, as the desktop build does).
#
# Only the .py files: on the desktop the host's folder also gets the built library and its files (Resources/,
# ShaderSource/ and the rest, copy_script.cmake), which the APK holds already

file(REMOVE_RECURSE "${DESTINATION}")
file(GLOB_RECURSE scripts RELATIVE "${SOURCE}" "${SOURCE}/*.py")

foreach(script IN LISTS scripts)
    if(script MATCHES "(^|/)(__pycache__|Resources|ShaderSource)/")
        continue()
    endif()

    get_filename_component(folder "${script}" DIRECTORY)
    file(COPY "${SOURCE}/${script}" DESTINATION "${DESTINATION}/${folder}")
endforeach()

file(COPY "${BINDING}" DESTINATION "${DESTINATION}")
