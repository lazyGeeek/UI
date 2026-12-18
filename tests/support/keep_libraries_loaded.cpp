// Under ASan on Linux, keeps every shared library loaded until the process
// exits.
//
// Graphics drivers (Mesa's lavapipe and llvmpipe, the Vulkan loader's ICDs)
// allocate memory from their own threads and never free it, and the Vulkan
// loader unloads them with dlclose() when the instance is destroyed. By the
// time LeakSanitizer reports at exit, their code is no longer mapped: the
// stack frames show "<unknown module>", so the library names in
// sanitizers/lsan.supp cannot match them and the test fails.
//
// The executable's dlclose() takes precedence over libc's for every library
// in the process, so making it a no-op keeps the drivers mapped and their
// leaks suppressible. Only the test executable has this, and only in ASan
// builds.

#if defined(__linux__)
#if defined(__SANITIZE_ADDRESS__)
#define UI_TESTS_ASAN 1
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
#define UI_TESTS_ASAN 1
#endif
#endif
#endif

#if defined(UI_TESTS_ASAN)
// NOLINTNEXTLINE(readability-identifier-naming): replaces libc's dlclose()
extern "C" int dlclose(void* /*handle*/) noexcept
{
    return 0;
}
#endif
