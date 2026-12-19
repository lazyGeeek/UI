#pragma once

#ifndef UI_USE_OPENGL
#error "UI is built with Vulkan; reconfigure with -DUI_USE_VULKAN=OFF"
#endif

#include "ui/platform.hpp"
#include "ui/renderers/renderer.hpp"

#include <string>
#include <string_view>

namespace UI::Renderers
{
    struct OpenGLRendererInit
    {
        // A GLFWwindow* or an SDL_Window*, depending on UI_PLATFORM.
        Platform::NativeWindow* Window = nullptr;
        // SDL3 only: the window's SDL_GLContext. Ignored with GLFW.
        void* GLContext = nullptr;
        std::string GlslVersion;
        bool InstallCallbacks = true;
    };

    class OpenGLRenderer final : public IRenderer
    {
    public:
        explicit OpenGLRenderer(OpenGLRendererInit init);
        ~OpenGLRenderer() override;

        void Init() override;
        void Shutdown() override;
        void NewFrame() override;
        void RenderDrawData(ImDrawData* drawData) override;
        void ReloadFonts() override;

        [[nodiscard]] bool IsInitialized() const override;
        [[nodiscard]] std::string_view GetName() const override;

    private:
        OpenGLRendererInit m_init;
        bool m_platformInitialized = false;
        bool m_initialized = false;
    };
} // namespace UI::Renderers

