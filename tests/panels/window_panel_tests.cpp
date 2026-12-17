#include "imgui_fixture.hpp"
#include "panels/window_panel.hpp"
#include "test_panels.hpp"

#include <gtest/gtest.h>
#include <imgui.h>
#include <imgui_internal.h>

#include <array>
#include <string>

namespace UI::Panels
{
    using TestSupport::ImGuiFixture;

    TEST(WindowPanelFlagsTest, DefaultSettingsOnlyAllowHorizontalScrollbar)
    {
        EXPECT_EQ(ToImGuiWindowFlags({}), ImGuiWindowFlags_HorizontalScrollbar);
    }

    TEST(WindowPanelFlagsTest, EachSettingMapsToItsFlag)
    {
        struct Case
        {
            const char* Name;
            WindowPanelSettings Settings;
            ImGuiWindowFlags Expected;
        };

        const auto cases = std::to_array<Case>({
            { .Name = "NoResize",
              .Settings = { .Resizable = false },
              .Expected = ImGuiWindowFlags_NoResize },
            { .Name = "NoMove",
              .Settings = { .Movable = false },
              .Expected = ImGuiWindowFlags_NoMove },
            { .Name = "NoDocking",
              .Settings = { .Dockable = false },
              .Expected = ImGuiWindowFlags_NoDocking },
            { .Name = "NoScrollable",
              .Settings = { .Scrollable = false },
              .Expected = ImGuiWindowFlags_NoScrollbar |
                          ImGuiWindowFlags_NoScrollWithMouse },
            { .Name = "NoBackground",
              .Settings = { .HideBackground = true },
              .Expected = ImGuiWindowFlags_NoBackground },
            { .Name = "ForceHorizontalScrollbar",
              .Settings = { .ForceHorizontalScrollbar = true },
              .Expected = ImGuiWindowFlags_AlwaysHorizontalScrollbar },
            { .Name = "ForceVerticalScrollbar",
              .Settings = { .ForceVerticalScrollbar = true },
              .Expected = ImGuiWindowFlags_AlwaysVerticalScrollbar },
            { .Name = "NoBringToFrontOnFocus",
              .Settings = { .BringToFrontOnFocus = false },
              .Expected = ImGuiWindowFlags_NoBringToFrontOnFocus },
            { .Name = "NoCollapse",
              .Settings = { .Collapsable = false },
              .Expected = ImGuiWindowFlags_NoCollapse },
            { .Name = "NoInputs",
              .Settings = { .AllowInputs = false },
              .Expected = ImGuiWindowFlags_NoInputs },
            { .Name = "NoTitleBar",
              .Settings = { .TitleBar = false },
              .Expected = ImGuiWindowFlags_NoTitleBar },
            { .Name = "AutoSize",
              .Settings = { .AutoSize = true },
              .Expected = ImGuiWindowFlags_AlwaysAutoResize },
        });

        for (const Case& testCase : cases) {
            const ImGuiWindowFlags flags =
                ToImGuiWindowFlags(testCase.Settings);
            EXPECT_EQ(flags & ~ImGuiWindowFlags_HorizontalScrollbar,
                      testCase.Expected)
                << testCase.Name;
        }
    }

    TEST(WindowPanelFlagsTest, DisallowHorizontalScrollbar)
    {
        EXPECT_EQ(ToImGuiWindowFlags({ .AllowHorizontalScrollbar = false }),
                  ImGuiWindowFlags_None);
    }

    TEST(WindowPanelFlagsTest, ClosableAndPaddingsAreNotFlags)
    {
        EXPECT_EQ(ToImGuiWindowFlags({ .Closable = false, .Paddings = false }),
                  ToImGuiWindowFlags({}));
    }

    // ---- State without ImGui
    // -------------------------------------------------

    TEST(WindowPanelTest, ConstructsWithTitleAndSettings)
    {
        const WindowPanelSettings settings { .Movable = false };
        const WindowPanel panel { "Inspector", settings };

        EXPECT_EQ(panel.GetTitle(), "Inspector");
        EXPECT_EQ(panel.GetSettings(), settings);
        EXPECT_TRUE(panel.IsOpened());
        EXPECT_FALSE(panel.IsHovered());
        EXPECT_FALSE(panel.IsFocused());
    }

    TEST(WindowPanelTest, OpenAndCloseInvokeCallbacksOnChangeOnly)
    {
        WindowPanel panel { "Panel" };
        int opens = 0;
        int closes = 0;
        panel.SetOnOpen([&opens] { ++opens; });
        panel.SetOnClose([&closes] { ++closes; });

        panel.Open(); // Already open.
        EXPECT_EQ(opens, 0);

        panel.Close();
        EXPECT_FALSE(panel.IsOpened());
        EXPECT_EQ(closes, 1);

        panel.Close(); // Already closed.
        EXPECT_EQ(closes, 1);

        panel.SetOpened(true);
        EXPECT_TRUE(panel.IsOpened());
        EXPECT_EQ(opens, 1);
    }

    TEST(WindowPanelTest, ImGuiLabelKeepsIdWhenTitleChanges)
    {
        WindowPanel panel { "Before" };
        const std::string before = panel.GetImGuiLabel();
        panel.SetTitle("After");
        const std::string after = panel.GetImGuiLabel();

        EXPECT_TRUE(before.starts_with("Before###"));
        EXPECT_TRUE(after.starts_with("After###"));
        EXPECT_EQ(before.substr(before.find("###")),
                  after.substr(after.find("###")));
    }

    TEST(WindowPanelTest, LabelsOfDifferentPanelsDiffer)
    {
        const WindowPanel first { "Same" };
        const WindowPanel second { "Same" };
        EXPECT_NE(first.GetImGuiLabel(), second.GetImGuiLabel());
    }

    TEST(WindowPanelTest, DefaultConfig)
    {
        const WindowPanel panel { "panel" };

        EXPECT_FLOAT_EQ(panel.GetPosition().x, 0.0f);
        EXPECT_FLOAT_EQ(panel.GetPosition().y, 0.0f);
        EXPECT_FLOAT_EQ(panel.GetSize().x, 0.0f);
        EXPECT_FLOAT_EQ(panel.GetSize().y, 0.0f);
    }

    // ---- Drawing
    // -------------------------------------------------------------

    using WindowPanelDrawTest = ImGuiFixture;

    namespace
    {
        // A window as an application would write one.
        class StatsWindow : public WindowPanel
        {
        public:
            StatsWindow() : WindowPanel("Stats")
            {}

            std::string DrawnIn;

        protected:
            void DrawContent() override
            {
                DrawnIn = ImGui::GetCurrentWindow()->Name;
                ImGui::TextUnformatted("FPS");
            }
        };
    } // namespace

    TEST_F(WindowPanelDrawTest, DerivedWindowDrawsItsContent)
    {
        StatsWindow panel;
        IPanel& base = panel;

        RunFrame([&] { base.Draw(); });

        EXPECT_EQ(panel.GetTitle(), "Stats");
        EXPECT_EQ(panel.DrawnIn, panel.GetImGuiLabel());
    }

    TEST_F(WindowPanelDrawTest, DefaultConfigWontBreak)
    {
        WindowPanel panel { "panel" };
        RunFrame([&] {
            panel.Draw();
            panel.Draw();
            panel.Draw();
        });

        EXPECT_GT(panel.GetPosition().x, 0.0f);
        EXPECT_GT(panel.GetPosition().y, 0.0f);
        EXPECT_GT(panel.GetSize().x, 0.0f);
        EXPECT_GT(panel.GetSize().y, 0.0f);
    }

    TEST_F(WindowPanelDrawTest, DrawsContentInsideItsOwnWindow)
    {
        TestSupport::ContentPanel<WindowPanel> panel { "Content" };
        std::string windowName;
        panel.SetContent(
            [&windowName] { windowName = ImGui::GetCurrentWindow()->Name; });

        RunFrame([&] { panel.Draw(); });

        EXPECT_EQ(windowName, panel.GetImGuiLabel());
        EXPECT_NE(ImGui::FindWindowByName(panel.GetImGuiLabel().c_str()),
                  nullptr);
    }

    TEST_F(WindowPanelDrawTest, ClosedPanelDrawsNothing)
    {
        TestSupport::ContentPanel<WindowPanel> panel { "Closed" };
        int calls = 0;
        panel.SetContent([&calls] { ++calls; });
        panel.Close();

        RunFrame([&] { panel.Draw(); });

        EXPECT_EQ(calls, 0);
        EXPECT_EQ(ImGui::FindWindowByName(panel.GetImGuiLabel().c_str()),
                  nullptr);
    }

    TEST_F(WindowPanelDrawTest, AppliesRequestedPositionAndSize)
    {
        WindowPanel panel { "Placed" };
        panel.SetPosition({ 40.0f, 50.0f });
        panel.SetSize({ 300.0f, 200.0f });

        RunFrame([&] { panel.Draw(); });

        EXPECT_FLOAT_EQ(panel.GetPosition().x, 40.0f);
        EXPECT_FLOAT_EQ(panel.GetPosition().y, 50.0f);
        EXPECT_FLOAT_EQ(panel.GetSize().x, 300.0f);
        EXPECT_FLOAT_EQ(panel.GetSize().y, 200.0f);
    }

    TEST_F(WindowPanelDrawTest, PendingPositionIsAppliedOnce)
    {
        WindowPanel panel { "Once" };
        panel.SetPosition({ 10.0f, 10.0f });
        RunFrame([&] { panel.Draw(); });

        EXPECT_FLOAT_EQ(panel.GetPosition().x, 10.0f);
        EXPECT_FLOAT_EQ(panel.GetPosition().y, 10.0f);

        ImGui::SetWindowPos(panel.GetImGuiLabel().c_str(), { 100.0f, 120.0f });
        RunFrame([&] { panel.Draw(); });

        EXPECT_FLOAT_EQ(panel.GetPosition().x, 100.0f);
        EXPECT_FLOAT_EQ(panel.GetPosition().y, 120.0f);
    }

    TEST_F(WindowPanelDrawTest, FocusRequestFocusesWindow)
    {
        WindowPanel first { "First" };
        WindowPanel second { "Second" };

        RunFrame([&] {
            first.Draw();
            second.Draw();
        });

        EXPECT_TRUE(first.IsFocused());
        EXPECT_TRUE(second.IsFocused());

        first.Focus();
        EXPECT_TRUE(first.IsFocused());
        EXPECT_TRUE(second.IsFocused());

        RunFrame([&] { first.Draw(); });

        EXPECT_TRUE(first.IsFocused());
        EXPECT_TRUE(second.IsFocused());

        RunFrame([&] { second.Draw(); });

        EXPECT_TRUE(first.IsFocused());
        EXPECT_TRUE(second.IsFocused());

        RunFrame([&] {
            first.Draw();
            second.Draw();
        });

        EXPECT_TRUE(first.IsFocused());
        EXPECT_FALSE(second.IsFocused());
    }

    TEST_F(WindowPanelDrawTest, AppearingOnlyOnFirstFrame)
    {
        WindowPanel panel { "Appearing" };

        RunFrame([&] { panel.Draw(); });
        EXPECT_TRUE(panel.IsAppearing());

        RunFrame([&] { panel.Draw(); });
        EXPECT_FALSE(panel.IsAppearing());
    }

    TEST_F(WindowPanelDrawTest, DisabledPaddingsRemovesWindowPadding)
    {
        TestSupport::ContentPanel<WindowPanel> panel { "NoPadding",
                                                       { .Paddings = false } };
        ImVec2 padding { -1.0f, -1.0f };
        panel.SetContent(
            [&padding] { padding = ImGui::GetCurrentWindow()->WindowPadding; });

        RunFrame([&] { panel.Draw(); });

        EXPECT_FLOAT_EQ(padding.x, 0.0f);
        EXPECT_FLOAT_EQ(padding.y, 0.0f);
        // The style is restored after Begin().
        EXPECT_GT(ImGui::GetStyle().WindowPadding.x, 0.0f);
    }
} // namespace UI::Panels
