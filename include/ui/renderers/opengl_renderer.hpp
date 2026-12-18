#pragma once

#ifndef UI_USE_OPENGL
#error "UI is built with Vulkan; reconfigure with -DUI_USE_VULKAN=OFF"
#endif

#include "ui/renderers/renderer.hpp"

#include <string>
#include <string_view>

struct GLFWwindow;

namespace UI::Renderers
{
    struct OpenGLRendererInit
    {
        GLFWwindow* Window = nullptr;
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

