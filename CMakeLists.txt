cmake_minimum_required(VERSION 3.25)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    include(UICheckTools)
    ui_check_build_tools()
endif()

project(UI LANGUAGES C CXX)

# ---- Options -----------------------------------------------------------------

option(UI_USE_VULKAN "Render ImGui with Vulkan (ON) or OpenGL 3 (OFF)" OFF)
option(UI_STRICT "Warnings as errors and clang-tidy in Debug" ${PROJECT_IS_TOP_LEVEL})
option(BUILD_TESTING "Build the unit tests" OFF)
option(ENABLE_ASAN "Build with ASan and UBSan" OFF)
option(ENABLE_TSAN "Build with TSan" OFF)
option(ENABLE_COVERAGE "Build with coverage instrumentation" OFF)

if(UI_USE_VULKAN)
    set(UI_RENDERER "Vulkan")
    set(UI_UNUSED_RENDERER "opengl_renderer")
else()
    set(UI_RENDERER "OpenGL")
    set(UI_UNUSED_RENDERER "vulkan_renderer")
endif()
message(STATUS "UI renderer: ${UI_RENDERER}")

if(PROJECT_IS_TOP_LEVEL)
    ui_check_compiler()
    if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
        set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
    endif()
endif()

# ---- Global settings ---------------------------------------------------------

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)

if(PROJECT_IS_TOP_LEVEL)
    include(UIOutputDirectories)
endif()

include(UIProjectOptions)
include(UIThirdParty)

# ---- Targets -----------------------------------------------------------------

file(GLOB_RECURSE UI_SOURCES CONFIGURE_DEPENDS "src/*.cpp")
file(GLOB_RECURSE UI_HEADERS CONFIGURE_DEPENDS "include/ui/*.hpp" "include/ui/*.inl")
list(FILTER UI_SOURCES EXCLUDE REGEX "/src/renderers/${UI_UNUSED_RENDERER}\\.cpp$")
list(FILTER UI_HEADERS EXCLUDE REGEX "/include/ui/renderers/${UI_UNUSED_RENDERER}\\.hpp$")

add_library(UI SHARED ${UI_SOURCES} ${UI_HEADERS})
add_library(UI::UI ALIAS UI)
target_compile_features(UI PUBLIC cxx_std_23)
target_include_directories(UI
    PUBLIC "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
    PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_definitions(UI PUBLIC
    $<IF:$<BOOL:${UI_USE_VULKAN}>,UI_USE_VULKAN,UI_USE_OPENGL>)

ui_link_thirdparty(UI)
ui_set_project_options(UI)

source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" FILES ${UI_SOURCES} ${UI_HEADERS})

# ---- Tests -------------------------------------------------------------------

if(BUILD_TESTING AND PROJECT_IS_TOP_LEVEL)
    enable_testing()
    add_subdirectory(tests)
endif()
