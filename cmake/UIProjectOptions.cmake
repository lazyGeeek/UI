include(UICheckTools)

if(UI_STRICT AND (CMAKE_BUILD_TYPE STREQUAL "Debug"
        OR "Debug" IN_LIST CMAKE_CONFIGURATION_TYPES))
    ui_check_clang_tidy()
endif()

if(ENABLE_ASAN AND ENABLE_TSAN)
    message(FATAL_ERROR "Enable only one of ENABLE_ASAN and ENABLE_TSAN.")
endif()

set(UI_INSTRUMENTATION_FLAGS "")
if(ENABLE_ASAN)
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
        if(MSVC)
            target_compile_options(${target} PRIVATE /W4 /WX)
        else()
            target_compile_options(${target} PRIVATE
                -Wall -Wextra -Wconversion -Wshadow -Werror)
        endif()

        if(CLANG_TIDY_EXECUTABLE)
            set_target_properties(${target} PROPERTIES CXX_CLANG_TIDY
                "$<$<CONFIG:Debug>:${CLANG_TIDY_EXECUTABLE};--warnings-as-errors=*>")
        endif()
    endif()

    target_compile_options(${target} PRIVATE ${UI_INSTRUMENTATION_FLAGS})
    target_link_options(${target} PRIVATE ${UI_INSTRUMENTATION_FLAGS})

    # Stale .gcda files from an earlier build make the instrumented program fail.
    if(ENABLE_COVERAGE)
        add_custom_command(TARGET ${target} PRE_LINK
            COMMAND "${CMAKE_COMMAND}"
                "-DDIRECTORY=${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles/${target}.dir"
                -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/UIRemoveCoverageData.cmake"
            VERBATIM)
    endif()
endfunction()
