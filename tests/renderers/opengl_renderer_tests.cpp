#include "glfw_fixture.hpp"
#include "panels/window_panel.hpp"
#include "test_panels.hpp"
#include "ui/renderers/opengl_renderer.hpp"
#include "ui/ui_manager.hpp"

#include <gtest/gtest.h>
#include <imgui.h>

#include <memory>

namespace UI::Renderers
{
    TEST(OpenGLRendererInitTest, NullWindowIsRejected)
    {
        EXPECT_THROW(OpenGLRenderer { OpenGLRendererInit {} },
                     std::invalid_argument);
    }

    class OpenGLRendererTest : public TestSupport::GlfwFixture
    {
    protected:
        using GlGetError = unsigned int (*)();

        void SetUp() override
        {
            CreateHiddenWindow(GLFW_OPENGL_API);

            if (IsSkipped() || HasFatalFailure())
                return;

            glfwMakeContextCurrent(m_window);
            m_glGetError =
                reinterpret_cast<GlGetError>(glfwGetProcAddress("glGetError"));
            ASSERT_NE(m_glGetError, nullptr);
        }

        [[nodiscard]] OpenGLRendererInit MakeInit() const
        {
            return OpenGLRendererInit { .Window = m_window,
                                        .GlslVersion = "#version 330",
                                        .InstallCallbacks = true };
        }

        GlGetError m_glGetError = nullptr;
    };

    TEST_F(OpenGLRendererTest, InitAndShutdownWithManager)
    {
        auto renderer = std::make_unique<OpenGLRenderer>(MakeInit());
        OpenGLRenderer* rendererPtr = renderer.get();

        EXPECT_FALSE(rendererPtr->IsInitialized());
        {
            const UIManager manager { std::move(renderer) };
            EXPECT_TRUE(rendererPtr->IsInitialized());
            EXPECT_EQ(rendererPtr->GetName(), "OpenGL");
        }
    }

    TEST_F(OpenGLRendererTest, RendersFramesWithoutGlErrors)
    {
        UIManager manager { std::make_unique<OpenGLRenderer>(MakeInit()) };

        manager.GetCanvas()
            .CreatePanel<TestSupport::ContentPanel<Panels::WindowPanel>>(
                "Hello")
            ->SetContent([] { ImGui::TextUnformatted("Hello, OpenGL"); });

        for (int frame = 0; frame < 3; ++frame) {
            manager.Render();
            glfwSwapBuffers(m_window);
        }

        EXPECT_GT(ImGui::GetDrawData()->TotalVtxCount, 0);
        EXPECT_EQ(m_glGetError(), 0U);
    }

    TEST_F(OpenGLRendererTest, LoadedFontIsUploadedBeforeNextFrame)
    {
        UIManager manager { std::make_unique<OpenGLRenderer>(MakeInit()) };
        manager.Render();

        const auto fonts = std::filesystem::path(UI_TEST_FONTS_DIR);
        ASSERT_TRUE(
            manager.LoadFont("cousine", fonts / "Cousine-Regular.ttf", 15.0f));
        ASSERT_TRUE(manager.UseFont("cousine"));
        manager.Render();

        EXPECT_FLOAT_EQ(ImGui::GetFontSize(), 15.0f);
        EXPECT_EQ(m_glGetError(), 0U);
    }
} // namespace UI::Renderers

