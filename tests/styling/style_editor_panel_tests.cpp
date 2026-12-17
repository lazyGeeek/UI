#include "mock_renderer.hpp"
#include "ui/styling/style.hpp"
#include "ui/styling/style_editor_panel.hpp"
#include "ui/ui_manager.hpp"

#include <gtest/gtest.h>
#include <imgui.h>
#include <imgui_internal.h>

#include <string>
#include <type_traits>

namespace UI::Styling
{
    namespace
    {
        ImVec4 WindowBgOf(EStyle style)
        {
            const ImGuiStyle saved = ImGui::GetStyle();
            ApplyStyle(style);
            const ImVec4 color = ImGui::GetStyle().Colors[ImGuiCol_WindowBg];
            ImGui::GetStyle() = saved;
            return color;
        }

        const ImGuiWindow* FindWindowTitled(const std::string& title)
        {
            for (const ImGuiWindow* window :
                 ImGui::GetCurrentContext()->Windows)
                if (std::string(window->Name).starts_with(title + "###"))
                    return window;

            return nullptr;
        }

        bool Equal(const ImVec4& a, const ImVec4& b)
        {
            return a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w;
        }

        class StyleEditorPanelTest : public ::testing::Test
        {
        protected:
            std::shared_ptr<TestSupport::RendererCalls> m_calls =
                std::make_shared<TestSupport::RendererCalls>();
            UIManager m_ui { std::make_unique<TestSupport::MockRenderer>(
                m_calls) };
        };
    } // namespace

    static_assert(std::is_base_of_v<Panels::IPanel, StyleEditorPanel>);

    TEST(StyleNamesTest, EveryStyleHasItsOwnName)
    {
        std::set<std::string> names;

        for (const EStyle style : AllStyles)
            names.emplace(ToString(style));

        EXPECT_EQ(names.size(), AllStyles.size());
        EXPECT_EQ(ToString(EStyle::CustomDark), "Custom Dark");
    }

    TEST_F(StyleEditorPanelTest, StartsOpenWithDefaultTitle)
    {
        const StyleEditorPanel panel { m_ui };

        EXPECT_EQ(panel.GetTitle(), "Style Editor");
        EXPECT_TRUE(panel.IsOpened());
        EXPECT_FALSE(panel.GetPreset().has_value());
    }

    TEST_F(StyleEditorPanelTest, DrawsEditorInItsWindowFromTheCanvas)
    {
        m_ui.GetCanvas().CreatePanel<StyleEditorPanel>(m_ui);

        m_ui.Render();
        m_ui.Render();

        ASSERT_NE(FindWindowTitled("Style Editor"), nullptr);
        EXPECT_GT(ImGui::GetDrawData()->TotalVtxCount, 0);
    }

    TEST_F(StyleEditorPanelTest, CustomTitleAndRequestedSize)
    {
        const auto panel =
            m_ui.GetCanvas().CreatePanel<StyleEditorPanel>(m_ui, "Theme");
        panel->SetPosition({ 10.0f, 20.0f });
        panel->SetSize({ 400.0f, 500.0f });

        m_ui.Render();

        const ImGuiWindow* window = FindWindowTitled("Theme");
        ASSERT_NE(window, nullptr);
        EXPECT_EQ(window->Pos.x, 10.0f);
        EXPECT_EQ(window->Pos.y, 20.0f);
        EXPECT_EQ(window->Size.x, 400.0f);
        EXPECT_EQ(window->Size.y, 500.0f);
    }

    TEST_F(StyleEditorPanelTest, ClosedPanelDrawsNoWindow)
    {
        const auto panel = m_ui.GetCanvas().CreatePanel<StyleEditorPanel>(m_ui);
        panel->Close();
        EXPECT_FALSE(panel->IsOpened());

        m_ui.Render();
        EXPECT_EQ(FindWindowTitled("Style Editor"), nullptr);
    }

    TEST_F(StyleEditorPanelTest, DrawingAloneChangesNeitherStyleNorFont)
    {
        m_ui.ApplyStyle(EStyle::ImLightStyle);
        m_ui.GetCanvas().CreatePanel<StyleEditorPanel>(m_ui);

        m_ui.Render();
        m_ui.Render();

        EXPECT_TRUE(Equal(ImGui::GetStyle().Colors[ImGuiCol_WindowBg],
                          WindowBgOf(EStyle::ImLightStyle)));

        EXPECT_EQ(m_ui.GetFontSize(), UIManager::DefaultFontSize);
        EXPECT_EQ(m_calls->ReloadFonts, 0);
    }

    TEST_F(StyleEditorPanelTest, SelectedPresetIsAppliedWhenDrawn)
    {
        m_ui.ApplyStyle(EStyle::ImLightStyle);
        const auto panel = m_ui.GetCanvas().CreatePanel<StyleEditorPanel>(m_ui);

        panel->SelectPreset(EStyle::CustomDark);
        EXPECT_FALSE(panel->GetPreset().has_value());

        m_ui.Render();

        EXPECT_EQ(panel->GetPreset(), EStyle::CustomDark);
        EXPECT_TRUE(Equal(ImGui::GetStyle().Colors[ImGuiCol_WindowBg],
                          WindowBgOf(EStyle::CustomDark)));
    }

    TEST_F(StyleEditorPanelTest, ClosedPanelDoesNotApplyPreset)
    {
        m_ui.ApplyStyle(EStyle::ImLightStyle);
        const auto panel = m_ui.GetCanvas().CreatePanel<StyleEditorPanel>(m_ui);
        panel->Close();
        panel->SelectPreset(EStyle::ImDarkStyle);

        m_ui.Render();
        EXPECT_FALSE(panel->GetPreset().has_value());

        panel->Open();
        m_ui.Render();
        EXPECT_EQ(panel->GetPreset(), EStyle::ImDarkStyle);
    }

} // namespace UI::Styling

