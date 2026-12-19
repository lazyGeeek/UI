include(FetchContent)
include(GoogleTest)

set(INSTALL_GTEST OFF)
set(gtest_force_shared_crt ON)
FetchContent_Declare(googletest
    URL https://github.com/google/googletest/releases/download/v1.17.0/googletest-1.17.0.tar.gz
    URL_HASH SHA256=65fab701d9829d38cb77c14acdc431d2108bfdbf8979e40eb8ae567edf10b27c
    DOWNLOAD_EXTRACT_TIMESTAMP OFF
    SYSTEM
    FIND_PACKAGE_ARGS NAMES GTest)
FetchContent_MakeAvailable(googletest)

file(GLOB_RECURSE UI_TEST_SOURCES CONFIGURE_DEPENDS "*.cpp")
list(FILTER UI_TEST_SOURCES EXCLUDE REGEX "/renderers/${UI_UNUSED_RENDERER}_tests\\.cpp$")
list(FILTER UI_TEST_SOURCES EXCLUDE REGEX "/platform/${UI_UNUSED_PLATFORM}_backend_tests\\.cpp$")
if(UI_USE_VULKAN)
    # The platform tests drive ImGui through the OpenGL renderer.
    list(FILTER UI_TEST_SOURCES EXCLUDE REGEX "/platform/")
endif()

add_executable(ui_tests ${UI_TEST_SOURCES})
target_link_libraries(ui_tests PRIVATE UI GTest::gtest_main)
target_include_directories(ui_tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/support"
    "${PROJECT_SOURCE_DIR}/src")
target_compile_definitions(ui_tests PRIVATE
    UI_TEST_FONTS_DIR="${UI_IMGUI_DIR}/misc/fonts")
ui_set_project_options(ui_tests)

source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" FILES ${UI_TEST_SOURCES})

set(UI_TEST_ENVIRONMENT "")
if(UI_PLATFORM STREQUAL "SDL3")
    # SDL's offscreen driver needs no display; set UI_TEST_VIDEO_DRIVER to
    # x11 or wayland to test with a real one.
    set(UI_TEST_VIDEO_DRIVER "offscreen" CACHE STRING "SDL video driver for the unit tests")
    list(APPEND UI_TEST_ENVIRONMENT "SDL_VIDEO_DRIVER=${UI_TEST_VIDEO_DRIVER}")
endif()
if(ENABLE_ASAN)
    list(APPEND UI_TEST_ENVIRONMENT
        "LSAN_OPTIONS=suppressions=${CMAKE_CURRENT_SOURCE_DIR}/sanitizers/lsan.supp:print_suppressions=0")
endif()

gtest_discover_tests(ui_tests
    WORKING_DIRECTORY "$<TARGET_FILE_DIR:ui_tests>"
    PROPERTIES ENVIRONMENT "${UI_TEST_ENVIRONMENT}"
    DISCOVERY_TIMEOUT 60)
