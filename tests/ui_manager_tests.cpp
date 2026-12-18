#include "mock_renderer.hpp"
#include "panels/window_panel.hpp"
#include "test_panels.hpp"
#include "ui/ui_manager.hpp"

#include <gtest/gtest.h>
#include <imgui.h>

#include <filesystem>
#include <fstream>
#include <string>
#include <utility>

namespace UI
{
    namespace
    {
        std::filesystem::path FontsDir()
        {
            return UI_TEST_FONTS_DIR;
        }

        class UIManagerTest : public ::testing::Test
        {
        protected:
            std::unique_ptr<UIManager>
            MakeManager(const std::filesystem::path& layoutFile = {})
            {
                return std::make_unique<UIManager>(
                    std::make_unique<TestSupport::MockRenderer>(m_calls),
                    layoutFile);
            }

            std::shared_ptr<TestSupport::RendererCalls> m_calls =
                std::make_shared<TestSupport::RendererCalls>();
        };

        std::filesystem::path TempFile(const std::string& name)
        {
            const std::filesystem::path path =
                std::filesystem::path(::testing::TempDir()) / name;
            std::filesystem::remove(path);
            return path;
        }
    } // namespace

    // ---- Lifetime
    // ------------------------------------------------------------

    TEST_F(UIManagerTest, NullRendererThrows)
    {
        EXPECT_THROW(UIManager { nullptr }, std::invalid_argument);
    }

    TEST_F(UIManagerTest, CreatesContextAndInitsRenderer)
    {
        const auto manager = MakeManager();

        EXPECT_NE(manager->GetContext(), nullptr);
        EXPECT_EQ(ImGui::GetCurrentContext(), manager->GetContext());
        EXPECT_EQ(m_calls->Init, 1);
        EXPECT_TRUE(manager->GetRenderer().IsInitialized());
        EXPECT_EQ(manager->GetRenderer().GetName(), "Mock");
    }

    TEST_F(UIManagerTest, DestructorShutsDownRendererAndContext)
    {
        auto manager = MakeManager();
        manager.reset();

        EXPECT_EQ(m_calls->Shutdown, 1);
        EXPECT_EQ(ImGui::GetCurrentContext(), nullptr);
    }

    TEST_F(UIManagerTest, FailedRendererInitDestroysContextAndRethrows)
    {
        EXPECT_THROW(UIManager { std::make_unique<TestSupport::MockRenderer>(
                         m_calls, true) },
                     std::runtime_error);
        EXPECT_EQ(ImGui::GetCurrentContext(), nullptr);
    }

    // ---- Frame
    // ---------------------------------------------------------------

    TEST_F(UIManagerTest, StartsWithEmptyCanvas)
    {
        const auto manager = MakeManager();
        EXPECT_EQ(manager->GetCanvas().GetPanelCount(), 0U);
    }

    TEST_F(UIManagerTest, RenderRunsOneFrameThroughRenderer)
    {
        const auto manager = MakeManager();
        manager->Render();
        manager->Render();

        EXPECT_EQ(m_calls->NewFrame, 2);
        EXPECT_EQ(m_calls->RenderDrawData, 2);
        EXPECT_EQ(m_calls->LastDrawData, ImGui::GetDrawData());
        EXPECT_EQ(ImGui::GetFrameCount(), 2);
    }

    TEST_F(UIManagerTest, RenderDrawsCanvasPanels)
    {
        const auto manager = MakeManager();
        int draws = 0;
        manager->GetCanvas()
            .CreatePanel<TestSupport::ContentPanel<Panels::WindowPanel>>(
                "Panel")
            ->SetContent([&draws] {
                ++draws;
                ImGui::TextUnformatted("Hello");
            });

        // A new window is hidden on its first frame, while ImGui measures it.
        manager->Render();
        manager->Render();

        EXPECT_EQ(draws, 2);
        ASSERT_NE(m_calls->LastDrawData, nullptr);
        EXPECT_GT(m_calls->LastDrawData->TotalVtxCount, 0);
    }

    TEST_F(UIManagerTest, EmptyCanvasStillRendersFrame)
    {
        const auto manager = MakeManager();
        manager->Render();
        EXPECT_EQ(m_calls->RenderDrawData, 1);
    }

    TEST_F(UIManagerTest, PanelsAreReleasedBeforeRendererShutdown)
    {
        auto manager = MakeManager();
        int shutdownsWhenReleased = -1;
        {
            // The panel records how often the renderer was shut down when
            // the panel is destroyed.
            auto calls = m_calls;
            auto panel = std::shared_ptr<TestSupport::FunctionPanel>(
                new TestSupport::FunctionPanel(),
                [calls, &shutdownsWhenReleased](TestSupport::FunctionPanel* p) {
                    shutdownsWhenReleased = calls->Shutdown;
                    delete p; // NOLINT(cppcoreguidelines-owning-memory)
                });
            manager->GetCanvas().AddPanel(std::move(panel));
        }

        manager.reset();
        EXPECT_EQ(shutdownsWhenReleased, 0);
        EXPECT_EQ(m_calls->Shutdown, 1);
    }

    // ---- Docking
    // -------------------------------------------------------------

    TEST_F(UIManagerTest, DockingToggle)
    {
        const auto manager = MakeManager();
        EXPECT_FALSE(manager->IsDockingEnabled());

        manager->EnableDocking(true);
        EXPECT_TRUE(manager->IsDockingEnabled());
        EXPECT_NE(ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_DockingEnable,
                  0);

        manager->EnableDocking(false);
        EXPECT_FALSE(manager->IsDockingEnabled());
    }

    TEST_F(UIManagerTest, DockspaceCanvasRenders)
    {
        const auto manager = MakeManager();
        manager->EnableDocking(true);
        manager->GetCanvas().SetDockspace(true);
        manager->GetCanvas().CreatePanel<Panels::WindowPanel>("Docked");

        EXPECT_NO_THROW(manager->Render());
        EXPECT_NO_THROW(manager->Render());
    }

    // ---- Layout
    // --------------------------------------------------------------

    TEST_F(UIManagerTest, NoLayoutFileDisablesLayoutSave)
    {
        const auto manager = MakeManager();
        EXPECT_FALSE(manager->IsLayoutSaveEnabled());
        EXPECT_EQ(ImGui::GetIO().IniFilename, nullptr);

        manager->EnableLayoutSave(true); // Nothing to save to.
        EXPECT_FALSE(manager->IsLayoutSaveEnabled());
    }

    TEST_F(UIManagerTest, LayoutFileEnablesLayoutSave)
    {
        const std::filesystem::path file =
            TempFile("ui_manager_layout_enabled.ini");
        const auto manager = MakeManager(file);

        EXPECT_TRUE(manager->IsLayoutSaveEnabled());
        EXPECT_EQ(manager->GetLayoutSaveFile(), file);
        EXPECT_EQ(std::string(ImGui::GetIO().IniFilename), file.string());

        manager->EnableLayoutSave(false);
        EXPECT_FALSE(manager->IsLayoutSaveEnabled());
        manager->EnableLayoutSave(true);
        EXPECT_TRUE(manager->IsLayoutSaveEnabled());
    }

    TEST_F(UIManagerTest, LayoutIsWrittenOnDestruction)
    {
        const std::filesystem::path file =
            TempFile("ui_manager_layout_written.ini");
        std::string panelId;
        {
            const auto manager = MakeManager(file);
            panelId = manager->GetCanvas()
                          .CreatePanel<Panels::WindowPanel>("Saved")
                          ->GetId()
                          .substr(2);
            manager->Render();
        }

        ASSERT_TRUE(std::filesystem::exists(file));
        std::ifstream stream { file };
        const std::string content { std::istreambuf_iterator<char>(stream),
                                    std::istreambuf_iterator<char>() };
        // ImGui saves "Title###id" windows under "###id": renaming keeps the
        // layout.
        EXPECT_NE(content.find("[Window][###" + panelId + "]"),
                  std::string::npos)
            << content;
    }

    TEST_F(UIManagerTest, LoadLayoutRestoresWindowPosition)
    {
        const std::filesystem::path file =
            TempFile("ui_manager_layout_load.ini");
        auto manager = MakeManager();
        const auto panel =
            manager->GetCanvas().CreatePanel<Panels::WindowPanel>("Restored");

        {
            std::ofstream stream { file };
            stream << "[Window][" << panel->GetImGuiLabel()
                   << "]\nPos=123,77\nSize=200,100\n";
        }
        manager->LoadLayout(file);
        manager->Render();

        EXPECT_FLOAT_EQ(panel->GetPosition().x, 123.0f);
        EXPECT_FLOAT_EQ(panel->GetPosition().y, 77.0f);
    }

    TEST_F(UIManagerTest, LayoutAutosaveFrequency)
    {
        const auto manager = MakeManager();
        manager->SetLayoutAutosaveFrequency(12.5f);
        EXPECT_FLOAT_EQ(manager->GetLayoutAutosaveFrequency(), 12.5f);
    }

    // ---- Fonts
    // ---------------------------------------------------------------

    TEST_F(UIManagerTest, LoadFontRejectsInvalidArguments)
    {
        const auto manager = MakeManager();

        EXPECT_EQ(
            manager->LoadFont("missing", FontsDir() / "missing.ttf", 16.0f)
                .error(),
            EFontError::FileNotFound);
        EXPECT_EQ(manager->LoadFont("dir", FontsDir(), 16.0f).error(),
                  EFontError::FileNotFound);
        EXPECT_EQ(
            manager->LoadFont("zero", FontsDir() / "ProggyClean.ttf", 0.0f)
                .error(),
            EFontError::InvalidSize);
        EXPECT_FALSE(manager->HasFont("missing"));
    }

    TEST_F(UIManagerTest, LoadFontReloadsFontsBeforeNextFrame)
    {
        const auto manager = MakeManager();

        ASSERT_TRUE(
            manager->LoadFont("proggy", FontsDir() / "ProggyClean.ttf", 13.0f)
                .has_value());
        EXPECT_TRUE(manager->HasFont("proggy"));
        EXPECT_EQ(m_calls->ReloadFonts, 0);

        manager->Render();
        EXPECT_EQ(m_calls->ReloadFonts, 1);

        manager->Render();
        EXPECT_EQ(m_calls->ReloadFonts, 1);
    }

    TEST_F(UIManagerTest, LoadFontTwiceWithSameIdFails)
    {
        const auto manager = MakeManager();
        ASSERT_TRUE(
            manager->LoadFont("font", FontsDir() / "ProggyClean.ttf", 13.0f));
        EXPECT_EQ(
            manager->LoadFont("font", FontsDir() / "Karla-Regular.ttf", 13.0f)
                .error(),
            EFontError::AlreadyLoaded);
    }

    TEST_F(UIManagerTest, UseFontSetsDefaultFont)
    {
        const auto manager = MakeManager();
        ASSERT_TRUE(manager->LoadFont("karla", FontsDir() / "Karla-Regular.ttf",
                                      18.0f));

        EXPECT_FALSE(manager->UseFont("unknown"));
        EXPECT_EQ(ImGui::GetIO().FontDefault, nullptr);

        EXPECT_TRUE(manager->UseFont("karla"));
        EXPECT_NE(ImGui::GetIO().FontDefault, nullptr);

        manager->Render();
        EXPECT_FLOAT_EQ(ImGui::GetFontSize(), 18.0f);

        manager->UseDefaultFont();
        EXPECT_EQ(ImGui::GetIO().FontDefault, nullptr);
    }

    TEST_F(UIManagerTest, UnloadFontForgetsIdAndResetsDefault)
    {
        const auto manager = MakeManager();
        ASSERT_TRUE(manager->LoadFont("karla", FontsDir() / "Karla-Regular.ttf",
                                      18.0f));
        ASSERT_TRUE(manager->UseFont("karla"));

        EXPECT_TRUE(manager->UnloadFont("karla"));
        EXPECT_FALSE(manager->HasFont("karla"));
        EXPECT_EQ(ImGui::GetIO().FontDefault, nullptr);
        EXPECT_FALSE(manager->UnloadFont("karla"));
        EXPECT_FALSE(manager->UseFont("karla"));
    }

    // ---- Style
    // ---------------------------------------------------------------

    TEST_F(UIManagerTest, FontSizeStartsAtImGuisDefault)
    {
        const auto manager = MakeManager();
        EXPECT_EQ(manager->GetFontSize(), UIManager::DefaultFontSize);
    }

    TEST_F(UIManagerTest, SetFontSizeRejectsSizesOutOfRange)
    {
        const auto manager = MakeManager();
        EXPECT_FALSE(manager->SetFontSize(0.0f));
        EXPECT_FALSE(manager->SetFontSize(UIManager::MinFontSize - 1.0f));
        EXPECT_FALSE(manager->SetFontSize(UIManager::MaxFontSize + 1.0f));
        EXPECT_EQ(manager->GetFontSize(), UIManager::DefaultFontSize);
        EXPECT_TRUE(manager->SetFontSize(UIManager::MinFontSize));
    }

    TEST_F(UIManagerTest, SetFontSizeRebuildsFontsBeforeNextFrame)
    {
        const auto manager = MakeManager();
        manager->Render();

        ASSERT_TRUE(manager->SetFontSize(20.0f));
        EXPECT_EQ(manager->GetFontSize(), 20.0f);
        EXPECT_EQ(m_calls->ReloadFonts, 0); // not inside a frame

        manager->Render();
        EXPECT_EQ(m_calls->ReloadFonts, 1);
        ASSERT_EQ(ImGui::GetIO().Fonts->Fonts.Size, 1);
        EXPECT_EQ(ImGui::GetIO().Fonts->Fonts.front()->FontSize, 20.0f);
    }

    TEST_F(UIManagerTest, SameFontSizeDoesNotRebuild)
    {
        const auto manager = MakeManager();
        EXPECT_TRUE(manager->SetFontSize(UIManager::DefaultFontSize));
        manager->Render();
        EXPECT_EQ(m_calls->ReloadFonts, 0);
    }

    TEST_F(UIManagerTest, SetFontSizeScalesLoadedFontsAndKeepsTheOneInUse)
    {
        const auto manager = MakeManager();
        ASSERT_TRUE(manager->LoadFont("karla", FontsDir() / "Karla-Regular.ttf",
                                      18.0f));
        ASSERT_TRUE(manager->UseFont("karla"));
        EXPECT_EQ(manager->GetFontSize(), 18.0f);

        ASSERT_TRUE(manager->SetFontSize(27.0f)); // 1.5 times
        manager->Render();

        ImGuiIO& io = ImGui::GetIO();
        ASSERT_NE(io.FontDefault, nullptr);
        EXPECT_EQ(io.FontDefault->FontSize, 27.0f);
        // 13 * 1.5 = 19.5, rounded to whole pixels.
        EXPECT_EQ(io.Fonts->Fonts.front()->FontSize, 20.0f);
        EXPECT_EQ(manager->GetFontSize(), 27.0f);

        // A font loaded afterwards is scaled the same way.
        ASSERT_TRUE(manager->LoadFont("roboto",
                                      FontsDir() / "Roboto-Medium.ttf", 10.0f));
        manager->Render();
        EXPECT_EQ(io.Fonts->Fonts.back()->FontSize, 15.0f);
    }

    TEST_F(UIManagerTest, PanelCanChangeFontSizeWhileDrawn)
    {
        const auto manager = MakeManager();
        manager->GetCanvas().CreatePanel<TestSupport::FunctionPanel>(
            [&manager] { manager->SetFontSize(16.0f); });

        EXPECT_NO_FATAL_FAILURE(manager->Render());
        EXPECT_NO_FATAL_FAILURE(manager->Render());
        EXPECT_EQ(ImGui::GetIO().Fonts->Fonts.front()->FontSize, 16.0f);
        EXPECT_EQ(m_calls->ReloadFonts, 1);
    }

    TEST_F(UIManagerTest, RebuildDropsUnloadedFonts)
    {
        const auto manager = MakeManager();
        ASSERT_TRUE(manager->LoadFont("karla", FontsDir() / "Karla-Regular.ttf",
                                      18.0f));
        manager->Render();
        EXPECT_EQ(ImGui::GetIO().Fonts->Fonts.Size, 2);

        manager->UnloadFont("karla");
        manager->SetFontSize(14.0f);
        manager->Render();
        EXPECT_EQ(ImGui::GetIO().Fonts->Fonts.Size, 1);
    }

    TEST_F(UIManagerTest, ApplyStyleChangesCurrentStyle)
    {
        const auto manager = MakeManager();
        manager->ApplyStyle(Styling::EStyle::CustomDark);
        EXPECT_FLOAT_EQ(ImGui::GetStyle().WindowPadding.x, 15.0f);

        manager->ApplyStyle(Styling::EStyle::ImLightStyle);
        ImGuiStyle light;
        ImGui::StyleColorsLight(&light);
        EXPECT_FLOAT_EQ(ImGui::GetStyle().Colors[ImGuiCol_WindowBg].x,
                        light.Colors[ImGuiCol_WindowBg].x);
    }
} // namespace UI

