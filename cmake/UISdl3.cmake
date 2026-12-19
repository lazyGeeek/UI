# SDL3 for the SDL3 platform: a parent's target, the build's binary output
# folder, or an installed SDL 3.2+.

set(UI_SDL3_INCLUDE_DIR "" CACHE PATH
    "Folder containing SDL3/SDL.h (optional search hint)")

# ---- 1. A parent's target ----------------------------------------------------

if(TARGET SDL3::SDL3)
    ui_alias_platform(SDL3::SDL3)
    message(STATUS "UI uses SDL3 from the target 'SDL3::SDL3'")
    return()
endif()

# ---- 2. The build's binary output folder ------------------------------------

ui_binary_output_dirs(ui_output_dirs)
if(ui_output_dirs)
    find_library(UI_SDL3_LIBRARY NAMES SDL3
        PATHS ${ui_output_dirs} NO_DEFAULT_PATH NO_CACHE)
endif()
find_path(UI_SDL3_INCLUDE NAMES SDL3/SDL.h
    HINTS "${UI_SDL3_INCLUDE_DIR}" NO_CACHE)

if(UI_SDL3_LIBRARY AND UI_SDL3_INCLUDE)
    add_library(ui_sdl3 SHARED IMPORTED GLOBAL)
    set_target_properties(ui_sdl3 PROPERTIES
        INTERFACE_INCLUDE_DIRECTORIES "${UI_SDL3_INCLUDE}")
    if(WIN32)
        cmake_path(GET UI_SDL3_LIBRARY PARENT_PATH ui_sdl3_dir)
        file(GLOB ui_sdl3_dll "${ui_sdl3_dir}/SDL3*.dll")
        set_target_properties(ui_sdl3 PROPERTIES
            IMPORTED_IMPLIB "${UI_SDL3_LIBRARY}"
            IMPORTED_LOCATION "${ui_sdl3_dll}")
    else()
        set_target_properties(ui_sdl3 PROPERTIES
            IMPORTED_LOCATION "${UI_SDL3_LIBRARY}")
    endif()
    ui_alias_platform(ui_sdl3)
    message(STATUS "UI uses SDL3 ${UI_SDL3_LIBRARY} (headers: ${UI_SDL3_INCLUDE})")
    return()
endif()

# ---- 3. An installed SDL3 ----------------------------------------------------

find_package(SDL3 3.2 CONFIG QUIET COMPONENTS SDL3-shared)
if(TARGET SDL3::SDL3)
    ui_alias_platform(SDL3::SDL3)
    message(STATUS "UI uses the installed SDL3 ${SDL3_VERSION}")
    return()
endif()

list(JOIN ui_output_dirs "\n    " ui_output_dirs_text)
message(FATAL_ERROR
    "UI_PLATFORM=SDL3 needs SDL 3.2+. Either:\n"
    "  - define an 'SDL3::SDL3' target before adding UI (the Window library's "
    "SDL3 branch does), or\n"
    "  - put the SDL3 library in the binary output folder:\n"
    "    ${ui_output_dirs_text}\n"
    "    and point to its headers with -DUI_SDL3_INCLUDE_DIR=<dir with "
    "SDL3/SDL.h>, or\n"
    "  - install SDL3 (e.g. libsdl3-dev) or set SDL3_DIR / CMAKE_PREFIX_PATH.")
