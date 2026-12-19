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

# find_library() cannot evaluate $<CONFIG>: expand it for each configuration.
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

# UI::platform names the windowing library's target. An ALIAS cannot point at
# another ALIAS, so it points at the target behind one.
function(ui_alias_platform target)
    get_target_property(aliased ${target} ALIASED_TARGET)
    if(aliased)
        set(target ${aliased})
    endif()
    add_library(UI::platform ALIAS ${target})
endfunction()

if(UI_PLATFORM STREQUAL "SDL3")
    include(UISdl3)
    set(UI_IMGUI_PLATFORM_SOURCE "${UI_IMGUI_DIR}/backends/imgui_impl_sdl3.cpp")
    set(UI_PLATFORM_DEFINITIONS "")
else()
    include(UIGlfw)
    ui_alias_platform(UI::glfw)
    set(UI_IMGUI_PLATFORM_SOURCE "${UI_IMGUI_DIR}/backends/imgui_impl_glfw.cpp")
    set(UI_PLATFORM_DEFINITIONS GLFW_INCLUDE_NONE)
endif()

# ---- ImGui -------------------------------------------------------------------

set(UI_IMGUI_SOURCES
    "${UI_IMGUI_DIR}/imgui.cpp"
    "${UI_IMGUI_DIR}/imgui_demo.cpp"
    "${UI_IMGUI_DIR}/imgui_draw.cpp"
    "${UI_IMGUI_DIR}/imgui_tables.cpp"
    "${UI_IMGUI_DIR}/imgui_widgets.cpp"
    "${UI_IMGUI_PLATFORM_SOURCE}")
if(UI_USE_VULKAN)
    list(APPEND UI_IMGUI_SOURCES "${UI_IMGUI_DIR}/backends/imgui_impl_vulkan.cpp")
else()
    list(APPEND UI_IMGUI_SOURCES "${UI_IMGUI_DIR}/backends/imgui_impl_opengl3.cpp")
endif()

add_library(ui_imgui OBJECT ${UI_IMGUI_SOURCES})
set_target_properties(ui_imgui PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_compile_options(ui_imgui PRIVATE $<IF:$<CXX_COMPILER_FRONTEND_VARIANT:MSVC>,/w,-w>)
target_compile_features(ui_imgui PUBLIC cxx_std_23)
target_compile_definitions(ui_imgui PUBLIC ${UI_PLATFORM_DEFINITIONS})
target_include_directories(ui_imgui SYSTEM PUBLIC "${UI_IMGUI_DIR}")
target_include_directories(ui_imgui SYSTEM PRIVATE
    $<TARGET_PROPERTY:UI::platform,INTERFACE_INCLUDE_DIRECTORIES>)
if(UI_USE_VULKAN)
    target_link_libraries(ui_imgui PUBLIC Vulkan::Vulkan)
endif()
source_group("thirdparty/imgui" FILES ${UI_IMGUI_SOURCES})

# ---- Linking -----------------------------------------------------------------

# ImGui's objects go into the target only, so the process has one ImGui.
function(ui_link_thirdparty target)
    target_sources(${target} PRIVATE $<TARGET_OBJECTS:ui_imgui>)
    target_include_directories(${target} SYSTEM PUBLIC
        "$<BUILD_INTERFACE:${UI_IMGUI_DIR}>")
    target_compile_definitions(${target} PUBLIC ${UI_PLATFORM_DEFINITIONS})
    target_link_libraries(${target} PUBLIC UI::platform)

    if(UI_USE_VULKAN)
        target_link_libraries(${target} PUBLIC Vulkan::Vulkan)
    else()
        target_link_libraries(${target} PRIVATE ${CMAKE_DL_LIBS})
    endif()

    if(WIN32)
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "$<TARGET_FILE:UI::platform>" "$<TARGET_FILE_DIR:${target}>"
            VERBATIM)
    endif()
endfunction()
