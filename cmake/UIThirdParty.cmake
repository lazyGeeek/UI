# ImGui, unpacked by thirdparty/build_dependencies.py into
# thirdparty/include/imgui (sources, backends and fonts). GLFW is not bundled.
#
# ImGui is compiled into the UI shared library itself, so that the application,
# the UI library and the tests share one copy of ImGui's global state.

set(UI_THIRDPARTY_DIR "${PROJECT_SOURCE_DIR}/thirdparty")
set(UI_IMGUI_DIR "${UI_THIRDPARTY_DIR}/include/imgui")

if(NOT EXISTS "${UI_IMGUI_DIR}/imgui.h")
    message(FATAL_ERROR
        "ImGui is missing. Run "
        "'python3 thirdparty/build_dependencies.py' from the UI folder first.")
endif()

if(UI_USE_VULKAN)
    find_package(Vulkan REQUIRED)
endif()

include(UIGlfw)

# ---- ImGui -------------------------------------------------------------------

set(UI_IMGUI_SOURCES
    "${UI_IMGUI_DIR}/imgui.cpp"
    "${UI_IMGUI_DIR}/imgui_demo.cpp"
    "${UI_IMGUI_DIR}/imgui_draw.cpp"
    "${UI_IMGUI_DIR}/imgui_tables.cpp"
    "${UI_IMGUI_DIR}/imgui_widgets.cpp"
    "${UI_IMGUI_DIR}/backends/imgui_impl_glfw.cpp")
if(UI_USE_VULKAN)
    list(APPEND UI_IMGUI_SOURCES "${UI_IMGUI_DIR}/backends/imgui_impl_vulkan.cpp")
else()
    list(APPEND UI_IMGUI_SOURCES "${UI_IMGUI_DIR}/backends/imgui_impl_opengl3.cpp")
endif()

add_library(ui_imgui OBJECT ${UI_IMGUI_SOURCES})
set_target_properties(ui_imgui PROPERTIES POSITION_INDEPENDENT_CODE ON)
# Third-party code: its warnings are not ours to fix.
target_compile_options(ui_imgui PRIVATE $<IF:$<CXX_COMPILER_FRONTEND_VARIANT:MSVC>,/w,-w>)
target_compile_features(ui_imgui PUBLIC cxx_std_23)
target_compile_definitions(ui_imgui PUBLIC GLFW_INCLUDE_NONE)
target_include_directories(ui_imgui SYSTEM PUBLIC "${UI_IMGUI_DIR}")
# GLFW headers only: the library is linked by UI itself.
target_include_directories(ui_imgui SYSTEM PRIVATE
    $<TARGET_PROPERTY:UI::glfw,INTERFACE_INCLUDE_DIRECTORIES>)
if(UI_USE_VULKAN)
    target_link_libraries(ui_imgui PUBLIC Vulkan::Vulkan)
endif()
source_group("thirdparty/imgui" FILES ${UI_IMGUI_SOURCES})

# ---- Linking -----------------------------------------------------------------

function(ui_link_thirdparty target)
    # ImGui objects become part of the target. Its usage requirements (include
    # directories, definitions, Vulkan) are forwarded to consumers, the objects
    # are not, so there is exactly one ImGui in the process.
    target_sources(${target} PRIVATE $<TARGET_OBJECTS:ui_imgui>)
    target_include_directories(${target} SYSTEM PUBLIC
        "$<BUILD_INTERFACE:${UI_IMGUI_DIR}>")
    target_compile_definitions(${target} PUBLIC GLFW_INCLUDE_NONE)

    # Public: the application passes its GLFWwindow* to UI, and the tests
    # call GLFW too.
    target_link_libraries(${target} PUBLIC UI::glfw)

    if(UI_USE_VULKAN)
        target_link_libraries(${target} PUBLIC Vulkan::Vulkan)
    else()
        # ImGui's OpenGL loader opens libGL at run time.
        target_link_libraries(${target} PRIVATE ${CMAKE_DL_LIBS})
    endif()

    # Windows has no rpath: put the GLFW DLL next to the binaries.
    if(WIN32)
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "$<TARGET_FILE:UI::glfw>" "$<TARGET_FILE_DIR:${target}>"
            VERBATIM)
    endif()
endfunction()

