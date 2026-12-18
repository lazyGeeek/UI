#include "ui/renderers/opengl_renderer.hpp"

#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_opengl3.h>
#include <imgui.h>

#include <stdexcept>
#include <utility>

namespace UI::Renderers
{
    OpenGLRenderer::OpenGLRenderer(OpenGLRendererInit init)
        : m_init(std::move(init))
    {
        if (m_init.Window == nullptr)
            throw std::invalid_argument(
                "OpenGLRenderer: Window must not be null");
    }

    OpenGLRenderer::~OpenGLRenderer()
    {
        Shutdown();
    }

    void OpenGLRenderer::Init()
    {
        if (m_initialized)
            return;

        if (!ImGui_ImplGlfw_InitForOpenGL(m_init.Window,
                                          m_init.InstallCallbacks))
            throw std::runtime_error(
                "OpenGLRenderer: failed to initialize the ImGui GLFW backend");

        m_platformInitialized = true;

        const char* glslVersion =
            m_init.GlslVersion.empty() ? nullptr : m_init.GlslVersion.c_str();

        if (!ImGui_ImplOpenGL3_Init(glslVersion)) {
            Shutdown();
            throw std::runtime_error("OpenGLRenderer: failed to initialize the "
                                     "ImGui OpenGL 3 backend");
        }

        m_initialized = true;
    }

    void OpenGLRenderer::Shutdown()
    {
        if (m_initialized)
            ImGui_ImplOpenGL3_Shutdown();

        m_initialized = false;

        if (m_platformInitialized)
            ImGui_ImplGlfw_Shutdown();

        m_platformInitialized = false;
    }

    void OpenGLRenderer::NewFrame()
    {
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
    }

    void OpenGLRenderer::RenderDrawData(ImDrawData* drawData)
    {
        if (drawData != nullptr)
            ImGui_ImplOpenGL3_RenderDrawData(drawData);
    }

    void OpenGLRenderer::ReloadFonts()
    {
        if (m_initialized)
            ImGui_ImplOpenGL3_DestroyDeviceObjects();
    }

    bool OpenGLRenderer::IsInitialized() const
    {
        return m_initialized;
    }

    std::string_view OpenGLRenderer::GetName() const
    {
        return "OpenGL";
    }
} // namespace UI::Renderers

