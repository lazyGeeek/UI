#include "platform/platform_backend.hpp"

#include <backends/imgui_impl_sdl3.h>
#include <imgui.h>

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_init.h>

#include <stdexcept>

namespace UI::Platform
{
    namespace
    {
        // GLFW lets ImGui install window callbacks; SDL has one event queue
        // that the application drains. An event watch sees every event as SDL
        // queues it, so ImGui gets its input however the application polls.
        // userdata is the ImGui context the backend was initialized for.
        bool SDLCALL eventWatch(void* userdata, SDL_Event* event)
        {
            // Events pushed from other threads must not reach ImGui, which is
            // not thread-safe.
            if (!SDL_IsMainThread())
                return true;

            ImGuiContext* previous = ImGui::GetCurrentContext();
            ImGui::SetCurrentContext(static_cast<ImGuiContext*>(userdata));
            ImGui_ImplSDL3_ProcessEvent(event);
            ImGui::SetCurrentContext(previous);

            return true;
        }

        void installWatch(bool installCallbacks)
        {
            if (!installCallbacks)
                return;

            if (!SDL_AddEventWatch(eventWatch, ImGui::GetCurrentContext())) {
                ImGui_ImplSDL3_Shutdown();
                throw std::runtime_error(
                    "UI: failed to add the SDL event watch for ImGui");
            }
        }
    } // namespace

    void InitForOpenGL(NativeWindow* window, void* glContext,
                       bool installCallbacks)
    {
        if (!ImGui_ImplSDL3_InitForOpenGL(window, glContext))
            throw std::runtime_error(
                "UI: failed to initialize the ImGui SDL3 backend");

        installWatch(installCallbacks);
    }

    void InitForVulkan(NativeWindow* window, bool installCallbacks)
    {
        if (!ImGui_ImplSDL3_InitForVulkan(window))
            throw std::runtime_error(
                "UI: failed to initialize the ImGui SDL3 backend");

        installWatch(installCallbacks);
    }

    void NewFrame()
    {
        ImGui_ImplSDL3_NewFrame();
    }

    void Shutdown()
    {
        // Removing a watch that was never added is harmless.
        SDL_RemoveEventWatch(eventWatch, ImGui::GetCurrentContext());
        ImGui_ImplSDL3_Shutdown();
    }
} // namespace UI::Platform
