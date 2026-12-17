set(UI_GLFW_INCLUDE_DIR "" CACHE PATH
    "Folder containing GLFW/glfw3.h (optional search hint)")

# The binary output folders of this build. Their names may contain $<CONFIG>,
# which find_library() cannot evaluate: expand it for each configuration.
function(ui_binary_output_dirs out_var)
    if(CMAKE_CONFIGURATION_TYPES)
        set(configs ${CMAKE_CONFIGURATION_TYPES})
    else()
        set(configs "${CMAKE_BUILD_TYPE}")
    endif()

    set(dirs "")
    foreach(kind IN ITEMS LIBRARY RUNTIME ARCHIVE)
        foreach(config IN LISTS configs)
            string(TOUPPER "${config}" config_upper)
            foreach(dir IN ITEMS "${CMAKE_${kind}_OUTPUT_DIRECTORY}"
                                 "${CMAKE_${kind}_OUTPUT_DIRECTORY_${config_upper}}")
                if(dir)
                    string(REPLACE "$<CONFIG>" "${config}" dir "${dir}")
                    list(APPEND dirs "${dir}")
                endif()
            endforeach()
        endforeach()
    endforeach()
    list(REMOVE_DUPLICATES dirs)
    set(${out_var} "${dirs}" PARENT_SCOPE)
endfunction()

if(TARGET glfw)
    add_library(UI::glfw ALIAS glfw)
    message(STATUS "UI uses GLFW from the target 'glfw'")
    return()
endif()

# ---- 2. The build's binary output folder ------------------------------------

ui_binary_output_dirs(ui_output_dirs)
if(ui_output_dirs)
    # Unix: the shared library itself. Windows: the import library.
    find_library(UI_GLFW_LIBRARY NAMES glfw glfw3dll glfw3
        PATHS ${ui_output_dirs} NO_DEFAULT_PATH NO_CACHE)
endif()
find_path(UI_GLFW_INCLUDE NAMES GLFW/glfw3.h
    HINTS "${UI_GLFW_INCLUDE_DIR}" NO_CACHE)

if(UI_GLFW_LIBRARY AND UI_GLFW_INCLUDE)
    add_library(ui_glfw SHARED IMPORTED GLOBAL)
    set_target_properties(ui_glfw PROPERTIES
        INTERFACE_INCLUDE_DIRECTORIES "${UI_GLFW_INCLUDE}")
    if(WIN32)
        cmake_path(GET UI_GLFW_LIBRARY PARENT_PATH ui_glfw_dir)
        file(GLOB ui_glfw_dll "${ui_glfw_dir}/glfw*.dll")
        set_target_properties(ui_glfw PROPERTIES
            IMPORTED_IMPLIB "${UI_GLFW_LIBRARY}"
            IMPORTED_LOCATION "${ui_glfw_dll}")
    else()
        set_target_properties(ui_glfw PROPERTIES
            IMPORTED_LOCATION "${UI_GLFW_LIBRARY}")
    endif()
    add_library(UI::glfw ALIAS ui_glfw)
    message(STATUS "UI uses GLFW ${UI_GLFW_LIBRARY} (headers: ${UI_GLFW_INCLUDE})")
    return()
endif()

# ---- 3. An installed GLFW ----------------------------------------------------

find_package(glfw3 3.3 CONFIG QUIET)
if(TARGET glfw)
    add_library(UI::glfw ALIAS glfw)
    message(STATUS "UI uses the installed GLFW ${glfw3_VERSION}")
    return()
endif()

if(UI_GLFW_LIBRARY)
    set(ui_glfw_found "Found ${UI_GLFW_LIBRARY}, but not GLFW/glfw3.h.")
elseif(UI_GLFW_INCLUDE)
    string(CONCAT ui_glfw_found "Found the headers in ${UI_GLFW_INCLUDE}, "
        "but no GLFW library in the binary output folder.")
else()
    set(ui_glfw_found "Found neither its library nor its headers.")
endif()
list(JOIN ui_output_dirs "\n    " ui_output_dirs_text)
message(FATAL_ERROR
    "UI needs GLFW 3.3+. ${ui_glfw_found}\n"
    "Either:\n"
    "  - put the GLFW library in the binary output folder:\n"
    "    ${ui_output_dirs_text}\n"
    "    and point to its headers with -DUI_GLFW_INCLUDE_DIR=<dir with "
    "GLFW/glfw3.h> (or CMAKE_INCLUDE_PATH / CMAKE_PREFIX_PATH), or\n"
    "  - install GLFW (e.g. libglfw3-dev) or set glfw3_DIR, or\n"
    "  - define a 'glfw' target before adding UI.")

