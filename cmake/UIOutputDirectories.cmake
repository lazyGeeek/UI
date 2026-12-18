# Puts binaries in bin/<arch>/<os>/<config>, for example bin/x86_64/linux/Debug.
# Test and instrumented builds get a suffix, so that presets don't overwrite each
# other's files. Only used when UI is the top-level project.

string(TOLOWER "${CMAKE_SYSTEM_PROCESSOR}" ui_arch)
string(TOLOWER "${CMAKE_SYSTEM_NAME}" ui_os)

set(ui_output_dir "${PROJECT_SOURCE_DIR}/bin/${ui_arch}/${ui_os}/$<CONFIG>")
if(ENABLE_ASAN) # ASan and UBSan
    string(APPEND ui_output_dir "-asan")
endif()
if(ENABLE_TSAN)
    string(APPEND ui_output_dir "-tsan")
endif()
if(ENABLE_COVERAGE)
    string(APPEND ui_output_dir "-coverage")
endif()
if(BUILD_TESTING AND NOT (ENABLE_ASAN OR ENABLE_TSAN OR ENABLE_COVERAGE))
    string(APPEND ui_output_dir "-tests")
endif()

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${ui_output_dir}")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${ui_output_dir}")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${ui_output_dir}")

