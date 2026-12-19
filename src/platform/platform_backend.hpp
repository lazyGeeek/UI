#pragma once

#include "ui/platform.hpp"

// ImGui's platform backend (input, cursor, clipboard, display size) for the
// windowing library UI is built with. Renderers call these around their own
// ImGui renderer backend. The current ImGui context is the one used.
namespace UI::Platform
{
    // With installCallbacks, UI feeds the window's input to ImGui itself:
    // GLFW callbacks, or an SDL event watch. Otherwise the application passes
    // events on (ImGui_ImplGlfw_* callbacks or ImGui_ImplSDL3_ProcessEvent).
    // glContext is the SDL_GLContext with SDL3 and is ignored with GLFW.
    // Throws std::runtime_error when ImGui's backend fails.
    void InitForOpenGL(NativeWindow* window, void* glContext,
                       bool installCallbacks);
    void InitForVulkan(NativeWindow* window, bool installCallbacks);

    void NewFrame();

    // Safe to call when not initialized.
    void Shutdown();
} // namespace UI::Platform
