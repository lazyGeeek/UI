#include "platform_fixture.hpp"
#include "ui/renderers/opengl_renderer.hpp"
#include "ui/ui_manager.hpp"

#include <SDL3/SDL_events.h>
#include <gtest/gtest.h>
#include <imgui.h>

#include <memory>

// SDL3 only: ImGui gets its input from an SDL event watch.
namespace UI::Platform
{
    class SDL3BackendTest : public TestSupport::PlatformFixture
    {
    protected:
        void SetUp() override
        {
            CreateHiddenWindow(TestSupport::EGraphicsApi::OpenGL);
            if (IsSkipped() || HasFatalFailure())
                return;

            MakeContextCurrent();
        }

        [[nodiscard]] std::unique_ptr<UIManager>
        MakeManager(bool installCallbacks) const
        {
            return std::make_unique<UIManager>(
                std::make_unique<Renderers::OpenGLRenderer>(
                    Renderers::OpenGLRendererInit {
                        .Window = m_window,
                        .GLContext = m_glContext,
                        .GlslVersion = "#version 330",
                        .InstallCallbacks = installCallbacks }));
        }

        // NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
        void PushMouseMotion(float x, float y) const
        {
            SDL_Event event {};
            event.type = SDL_EVENT_MOUSE_MOTION;
            event.motion.windowID = SDL_GetWindowID(m_window);
            event.motion.x = x;
            event.motion.y = y;
            ASSERT_TRUE(SDL_PushEvent(&event)) << SDL_GetError();

            // The application drains the queue as usual.
            SDL_Event drained {};
            while (SDL_PollEvent(&drained)) {
            }
        }
    };

    TEST_F(SDL3BackendTest, EventWatchFeedsImGui)
    {
        auto manager = MakeManager(true);
        manager->Render();

        PushMouseMotion(42.0f, 24.0f);
        manager->Render();

        EXPECT_FLOAT_EQ(ImGui::GetIO().MousePos.x, 42.0f);
        EXPECT_FLOAT_EQ(ImGui::GetIO().MousePos.y, 24.0f);
    }

    TEST_F(SDL3BackendTest, NoWatchWithoutCallbacks)
    {
        auto manager = MakeManager(false);
        manager->Render();

        PushMouseMotion(42.0f, 24.0f);
        manager->Render();

        EXPECT_NE(ImGui::GetIO().MousePos.x, 42.0f);
    }

    TEST_F(SDL3BackendTest, WatchIsRemovedWithTheManager)
    {
        MakeManager(true).reset();

        // With the watch left behind, this would use a destroyed context.
        PushMouseMotion(1.0f, 2.0f);
        SUCCEED();
    }
} // namespace UI::Platform
