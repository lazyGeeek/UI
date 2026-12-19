#pragma once

// The windowing library UI is built for, chosen with the UI_PLATFORM CMake
// option. UI_PLATFORM_GLFW or UI_PLATFORM_SDL3 is passed on to everything
// that links to UI.

#include <string_view>

#if defined(UI_PLATFORM_SDL3)
struct SDL_Window;
#elif defined(UI_PLATFORM_GLFW)
struct GLFWwindow;
#else
#error "Define UI_PLATFORM_GLFW or UI_PLATFORM_SDL3 (link to the UI target)"
#endif

namespace UI::Platform
{
#if defined(UI_PLATFORM_SDL3)
    // The native window renderers attach ImGui to.
    using NativeWindow = SDL_Window;
    inline constexpr std::string_view Name = "SDL3";
#else
    using NativeWindow = GLFWwindow;
    inline constexpr std::string_view Name = "GLFW";
#endif
} // namespace UI::Platform
