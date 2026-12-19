#include "platform/platform_backend.hpp"

#include <backends/imgui_impl_glfw.h>

#include <stdexcept>

namespace UI::Platform
{
    void InitForOpenGL(NativeWindow* window, void* /*glContext*/,
                       bool installCallbacks)
    {
        if (!ImGui_ImplGlfw_InitForOpenGL(window, installCallbacks))
            throw std::runtime_error(
                "UI: failed to initialize the ImGui GLFW backend");
    }

    void InitForVulkan(NativeWindow* window, bool installCallbacks)
    {
        if (!ImGui_ImplGlfw_InitForVulkan(window, installCallbacks))
            throw std::runtime_error(
                "UI: failed to initialize the ImGui GLFW backend");
    }

    void NewFrame()
    {
        ImGui_ImplGlfw_NewFrame();
    }

    void Shutdown()
    {
        ImGui_ImplGlfw_Shutdown();
    }
} // namespace UI::Platform
