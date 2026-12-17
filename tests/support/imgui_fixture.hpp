#pragma once

#include <gtest/gtest.h>
#include <imgui.h>

namespace UI::TestSupport
{
    inline void PrepareHeadlessIO()
    {
        ImGuiIO& io = ImGui::GetIO();
        io.DisplaySize = ImVec2 { 1280.0f, 720.0f };
        io.DeltaTime = 1.0f / 60.0f;

        if (!io.Fonts->IsBuilt())
            io.Fonts->Build();
    }

    class ImGuiFixture : public ::testing::Test
    {
    protected:
        void SetUp() override
        {
            m_context = ImGui::CreateContext();
            ImGui::GetIO().IniFilename = nullptr;
            PrepareHeadlessIO();
        }

        void TearDown() override
        {
            if (m_inFrame)
                EndFrame();

            ImGui::DestroyContext(m_context);
            m_context = nullptr;
        }

        void BeginFrame()
        {
            ImGui::NewFrame();
            m_inFrame = true;
        }

        void EndFrame()
        {
            ImGui::Render();
            m_inFrame = false;
        }

        template <typename Draw> void RunFrame(Draw&& draw)
        {
            BeginFrame();
            draw();
            EndFrame();
        }

        ImGuiContext* m_context = nullptr;

    private:
        bool m_inFrame = false;
    };
} // namespace UI::TestSupport

