#include "imgui_fixture.hpp"
#include "panels/window_panel.hpp"
#include "test_panels.hpp"
#include "ui/canvas.hpp"

#include <gtest/gtest.h>
#include <imgui.h>
#include <imgui_internal.h>

#include <format>
#include <functional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace UI
{
    namespace
    {
        class LoggingPanel : public Panels::IPanel
        {
        public:
            LoggingPanel(std::vector<std::string>& log, std::string name)
                : m_log(log), m_name(std::move(name))
            {}

            void Draw() override
            {
                m_log.push_back(m_name);

                if (m_action)
                    m_action();
            }

            void SetAction(std::function<void()> action)
            {
                m_action = std::move(action);
            }

        private:
            std::vector<std::string>& m_log;
            std::string m_name;
            std::function<void()> m_action;
        };
    } // namespace

    // ---- Panel management
    // ----------------------------------------------------

    TEST(CanvasTest, StartsEmptyWithoutDockspace)
    {
        const Canvas canvas;
        EXPECT_EQ(canvas.GetPanelCount(), 0U);
        EXPECT_TRUE(canvas.GetPanels().empty());
        EXPECT_FALSE(canvas.IsDockspace());
    }

    TEST(CanvasTest, CreatePanelReturnsTypedPanelOnCanvas)
    {
        Canvas canvas;
        const std::shared_ptr<Panels::WindowPanel> panel =
            canvas.CreatePanel<Panels::WindowPanel>("Window");

        ASSERT_NE(panel, nullptr);
        EXPECT_EQ(panel->GetTitle(), "Window");
        EXPECT_EQ(canvas.GetPanelCount(), 1U);
        EXPECT_TRUE(canvas.HasPanel(panel));
    }

    TEST(CanvasTest, AddPanelRejectsNullAndDuplicates)
    {
        Canvas canvas;
        const auto panel = std::make_shared<Panels::WindowPanel>("Window");

        EXPECT_FALSE(canvas.AddPanel(nullptr));
        EXPECT_TRUE(canvas.AddPanel(panel));
        EXPECT_FALSE(canvas.AddPanel(panel));
        EXPECT_EQ(canvas.GetPanelCount(), 1U);
    }

    TEST(CanvasTest, RemovePanelReportsWhetherItWasPresent)
    {
        Canvas canvas;
        const auto kept = canvas.CreatePanel<Panels::WindowPanel>("Kept");
        const std::shared_ptr<Panels::IPanel> removed =
            canvas.CreatePanel<Panels::WindowPanel>("Removed");

        EXPECT_TRUE(canvas.RemovePanel(removed));
        EXPECT_FALSE(canvas.RemovePanel(removed));
        EXPECT_FALSE(canvas.HasPanel(removed));
        EXPECT_TRUE(canvas.HasPanel(kept));
        EXPECT_EQ(canvas.GetPanelCount(), 1U);
    }

    TEST(CanvasTest, RemoveAllPanels)
    {
        Canvas canvas;
        canvas.CreatePanel<Panels::WindowPanel>("A");
        canvas.CreatePanel<Panels::WindowPanel>("B");

        canvas.RemoveAllPanels();
        EXPECT_EQ(canvas.GetPanelCount(), 0U);
    }

    TEST(CanvasTest, CanvasKeepsPanelsAlive)
    {
        Canvas canvas;
        std::weak_ptr<Panels::WindowPanel> weak =
            canvas.CreatePanel<Panels::WindowPanel>("Owned");
        EXPECT_FALSE(weak.expired());

        canvas.RemoveAllPanels();
        EXPECT_TRUE(weak.expired());
    }

    TEST(CanvasTest, PanelsCanBeAddedFromSeveralThreads)
    {
        constexpr int threadCount = 8;
        constexpr int panelsPerThread = 50;

        Canvas canvas;
        std::vector<std::jthread> threads;
        threads.reserve(threadCount);

        for (int i = 0; i < threadCount; ++i)
            threads.emplace_back([&canvas] {
                for (int j = 0; j < panelsPerThread; ++j) {
                    const auto panel =
                        canvas.CreatePanel<TestSupport::FunctionPanel>();

                    if (j % 2 == 1)
                        canvas.RemovePanel(panel);
                }
            });

        threads.clear(); // Joins.

        EXPECT_EQ(canvas.GetPanelCount(),
                  static_cast<std::size_t>(threadCount * panelsPerThread / 2));
    }

    TEST(CanvasTest, GetPanelsReturnsSnapshot)
    {
        Canvas canvas;
        const auto first = canvas.CreatePanel<TestSupport::FunctionPanel>();
        const auto snapshot = canvas.GetPanels();

        canvas.CreatePanel<TestSupport::FunctionPanel>();
        ASSERT_EQ(snapshot.size(), 1U);
        EXPECT_EQ(snapshot.front(), first);
        EXPECT_EQ(canvas.GetPanelCount(), 2U);
    }

    TEST(CanvasTest, DockspaceFlag)
    {
        Canvas canvas;
        canvas.SetDockspace(true);
        EXPECT_TRUE(canvas.IsDockspace());
        canvas.SetDockspace(false);
        EXPECT_FALSE(canvas.IsDockspace());
    }

    // ---- Drawing
    // -------------------------------------------------------------

    using CanvasDrawTest = TestSupport::ImGuiFixture;

    TEST_F(CanvasDrawTest, DrawsEnabledPanelsInOrder)
    {
        std::vector<std::string> log;
        Canvas canvas;
        canvas.CreatePanel<LoggingPanel>(log, "first");
        canvas.CreatePanel<LoggingPanel>(log, "second")->SetEnabled(false);
        canvas.CreatePanel<LoggingPanel>(log, "third");

        RunFrame([&] { canvas.Draw(); });

        EXPECT_EQ(log, (std::vector<std::string> { "first", "third" }));
    }

    TEST_F(CanvasDrawTest, DisabledPanelIsSkippedUntilEnabledAgain)
    {
        std::vector<std::string> log;
        Canvas canvas;
        const auto panel = canvas.CreatePanel<LoggingPanel>(log, "panel");

        panel->SetEnabled(false);
        RunFrame([&] { canvas.Draw(); });
        EXPECT_TRUE(log.empty());
        EXPECT_TRUE(canvas.HasPanel(panel));

        panel->SetEnabled(true);
        RunFrame([&] { canvas.Draw(); });
        EXPECT_EQ(log, (std::vector<std::string> { "panel" }));
    }

    TEST_F(CanvasDrawTest, PanelAddedFromAnotherThreadIsDrawn)
    {
        Canvas canvas;
        int draws = 0;

        std::thread([&] {
            canvas.CreatePanel<TestSupport::FunctionPanel>(
                [&draws] { ++draws; });
        }).join();

        RunFrame([&] { canvas.Draw(); });
        EXPECT_EQ(draws, 1);
    }

    TEST_F(CanvasDrawTest, PanelCanRemoveItselfWhileDrawn)
    {
        std::vector<std::string> log;
        Canvas canvas;
        const auto self = canvas.CreatePanel<LoggingPanel>(log, "self");
        canvas.CreatePanel<LoggingPanel>(log, "next");

        self->SetAction([&canvas, weak = std::weak_ptr(self)] {
            canvas.RemovePanel(weak.lock());
        });

        RunFrame([&] { canvas.Draw(); });
        EXPECT_EQ(log, (std::vector<std::string> { "self", "next" }));
        EXPECT_EQ(canvas.GetPanelCount(), 1U);

        log.clear();
        RunFrame([&] { canvas.Draw(); });
        EXPECT_EQ(log, (std::vector<std::string> { "next" }));
    }

    TEST_F(CanvasDrawTest, PanelAddedWhileDrawnIsDrawnNextFrame)
    {
        std::vector<std::string> log;
        Canvas canvas;
        const auto adder = canvas.CreatePanel<LoggingPanel>(log, "adder");

        adder->SetAction([&] {
            if (canvas.GetPanelCount() == 1)
                canvas.CreatePanel<LoggingPanel>(log, "added");
        });

        RunFrame([&] { canvas.Draw(); });
        EXPECT_EQ(log, (std::vector<std::string> { "adder" }));

        log.clear();
        RunFrame([&] { canvas.Draw(); });
        EXPECT_EQ(log, (std::vector<std::string> { "adder", "added" }));
    }

    namespace
    {
        std::string DockspaceWindowName()
        {
            // The host window ImGui::DockSpaceOverViewport() creates.
            return std::format("WindowOverViewport_{:08X}",
                               ImGui::GetMainViewport()->ID);
        }
    } // namespace

    TEST_F(CanvasDrawTest, DockspaceNotDrawnWhenDockingDisabled)
    {
        Canvas canvas;
        canvas.SetDockspace(true);

        RunFrame([&] { canvas.Draw(); });
        EXPECT_EQ(ImGui::FindWindowByName(DockspaceWindowName().c_str()),
                  nullptr);
    }

    TEST_F(CanvasDrawTest, DockspaceDrawnWhenDockingEnabled)
    {
        ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;
        Canvas canvas;

        RunFrame([&] { canvas.Draw(); });
        EXPECT_EQ(ImGui::FindWindowByName(DockspaceWindowName().c_str()),
                  nullptr);

        canvas.SetDockspace(true);
        RunFrame([&] { canvas.Draw(); });
        EXPECT_NE(ImGui::FindWindowByName(DockspaceWindowName().c_str()),
                  nullptr);
    }
} // namespace UI

