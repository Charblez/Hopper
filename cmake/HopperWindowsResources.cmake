# Embeds the icon, version info and manifest into appHopper on Windows.

if(MINGW)
    # GNU windres fails when CMake passes target -I include paths containing
    # spaces (e.g. a build or source directory with spaces). Compile the icon
    # resource directly from rsc/windows with no -I flags instead.
    get_filename_component(HOPPER_CXX_COMPILER_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
    find_program(HOPPER_WINDRES
        NAMES windres llvm-windres x86_64-w64-mingw32-windres
        HINTS "${HOPPER_CXX_COMPILER_DIR}"
        NO_DEFAULT_PATH
    )
    if(NOT HOPPER_WINDRES AND CMAKE_RC_COMPILER)
        set(HOPPER_WINDRES "${CMAKE_RC_COMPILER}")
    endif()
    if(NOT HOPPER_WINDRES)
        find_program(HOPPER_WINDRES
            NAMES windres llvm-windres x86_64-w64-mingw32-windres
        )
    endif()
    if(NOT HOPPER_WINDRES)
        message(FATAL_ERROR "Could not locate windres alongside ${CMAKE_CXX_COMPILER} or in PATH.")
    endif()

    set(HOPPER_ICON_RESOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/rsc/windows")
    set(HOPPER_ICON_OBJ "${CMAKE_CURRENT_BINARY_DIR}/app_icon_res.obj")
    get_filename_component(HOPPER_WINDRES_DIR "${HOPPER_WINDRES}" DIRECTORY)
    file(TO_NATIVE_PATH "${HOPPER_WINDRES_DIR}" HOPPER_WINDRES_DIR_NATIVE)

    if(CMAKE_VERSION VERSION_GREATER_EQUAL "3.25")
        set(HOPPER_WINDRES_CMD
            "${CMAKE_COMMAND}" -E env --modify "PATH=path_list_prepend:${HOPPER_WINDRES_DIR_NATIVE}" --
            "${HOPPER_WINDRES}"
        )
    else()
        set(HOPPER_WINDRES_CMD "${HOPPER_WINDRES}")
    endif()

    add_custom_command(
        OUTPUT "${HOPPER_ICON_OBJ}"
        COMMAND ${HOPPER_WINDRES_CMD} -O coff -i app_icon.rc -o "${HOPPER_ICON_OBJ}"
        DEPENDS
            "${HOPPER_ICON_RESOURCE_DIR}/app_icon.rc"
            "${HOPPER_ICON_RESOURCE_DIR}/hopper.ico"
            "${HOPPER_ICON_RESOURCE_DIR}/hopper.manifest"
        WORKING_DIRECTORY "${HOPPER_ICON_RESOURCE_DIR}"
        COMMENT "Compiling Windows application resources"
        VERBATIM
    )
    set_source_files_properties("${HOPPER_ICON_OBJ}" PROPERTIES
        GENERATED TRUE
        EXTERNAL_OBJECT TRUE
    )
    target_sources(appHopper PRIVATE "${HOPPER_ICON_OBJ}")
else()
    enable_language(RC)
    set_source_files_properties(rsc/windows/app_icon.rc PROPERTIES
        OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/rsc/windows/hopper.ico"
    )
    target_sources(appHopper PRIVATE
        rsc/windows/app_icon.rc
        rsc/windows/hopper.manifest
    )
    target_include_directories(appHopper PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/rsc/windows")
endif()
