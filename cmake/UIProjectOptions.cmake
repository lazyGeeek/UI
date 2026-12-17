# Warnings, clang-tidy and instrumentation shared by all targets of this project.
# They are set per target so that third-party code (ImGui, GLFW) is not affected.

include(UICheckTools)

if(UI_STRICT AND (CMAKE_BUILD_TYPE STREQUAL "Debug"
        OR "Debug" IN_LIST CMAKE_CONFIGURATION_TYPES))
    ui_check_clang_tidy()
endif()

if(ENABLE_ASAN AND ENABLE_TSAN)
    message(FATAL_ERROR
        "TSan can't be combined with ASan. Enable only one of "
        "ENABLE_ASAN and ENABLE_TSAN.")
endif()

set(UI_INSTRUMENTATION_FLAGS "")
if(ENABLE_ASAN) # ASan and UBSan
    list(APPEND UI_INSTRUMENTATION_FLAGS
        -fsanitize=address,undefined
        -fno-sanitize-recover=all
        -fno-omit-frame-pointer)
endif()
if(ENABLE_TSAN)
    list(APPEND UI_INSTRUMENTATION_FLAGS
        -fsanitize=thread
        -fno-omit-frame-pointer)
endif()
if(ENABLE_COVERAGE)
    list(APPEND UI_INSTRUMENTATION_FLAGS --coverage)
endif()
if(UI_INSTRUMENTATION_FLAGS)
    ui_check_instrumentation_flags(${UI_INSTRUMENTATION_FLAGS})
endif()

function(ui_set_project_options target)
    if(UI_STRICT)
        # Warnings are errors.
        if(MSVC) # clang-cl
            target_compile_options(${target} PRIVATE /W4 /WX)
        else()
            target_compile_options(${target} PRIVATE
                -Wall -Wextra -Wconversion -Wshadow -Werror)
        endif()

        # Run clang-tidy while compiling, in Debug only.
        if(CLANG_TIDY_EXECUTABLE)
            set_target_properties(${target} PROPERTIES CXX_CLANG_TIDY
                "$<$<CONFIG:Debug>:${CLANG_TIDY_EXECUTABLE};--warnings-as-errors=*>")
        endif()
    endif()

    target_compile_options(${target} PRIVATE ${UI_INSTRUMENTATION_FLAGS})
    target_link_options(${target} PRIVATE ${UI_INSTRUMENTATION_FLAGS})
endfunction()

