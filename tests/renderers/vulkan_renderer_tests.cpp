#include "panels/window_panel.hpp"
#include "platform_fixture.hpp"
#include "test_panels.hpp"
#include "ui/renderers/vulkan_renderer.hpp"
#include "ui/ui_manager.hpp"
#include "vulkan_offscreen.hpp"

#include <gtest/gtest.h>
#include <imgui.h>

#include <memory>

namespace UI::Renderers
{
    TEST(VulkanRendererInitTest, DefaultInitIsRejected)
    {
        EXPECT_THROW(VulkanRenderer { VulkanRendererInit {} },
                     std::invalid_argument);
    }

    class VulkanRendererTest : public TestSupport::PlatformFixture
    {
    protected:
        void SetUp() override
        {
            CreateHiddenWindow(TestSupport::EGraphicsApi::Vulkan);

            if (IsSkipped() || HasFatalFailure())
                return;

            if (const std::string_view error = m_vulkan.Create();
                !error.empty())
                UI_SKIP_WITHOUT_GPU(error);
        }

        [[nodiscard]] VulkanRendererInit MakeInit() const
        {
            return VulkanRendererInit {
                .Window = m_window,
                .Instance = m_vulkan.Instance,
                .PhysicalDevice = m_vulkan.PhysicalDevice,
                .Device = m_vulkan.Device,
                .QueueFamily = m_vulkan.QueueFamily,
                .Queue = m_vulkan.Queue,
                .RenderPass = m_vulkan.RenderPass,
                .MinImageCount = 2,
                .ImageCount = 2,
            };
        }

        void RenderFrame(UIManager& manager, VulkanRenderer& renderer)
        {
            const VkResult result =
                m_vulkan.Render([&](VkCommandBuffer commandBuffer) {
                    renderer.SetCommandBuffer(commandBuffer);
                    manager.Render();
                });

            ASSERT_EQ(result, VK_SUCCESS);
        }

        TestSupport::VulkanOffscreen m_vulkan;
    };

    TEST_F(VulkanRendererTest, InvalidImageCountsAreRejected)
    {
        VulkanRendererInit init = MakeInit();
        init.MinImageCount = 1;
        EXPECT_THROW(VulkanRenderer { init }, std::invalid_argument);

        init = MakeInit();
        init.ImageCount = 1;
        EXPECT_THROW(VulkanRenderer { init }, std::invalid_argument);

        init = MakeInit();
        init.RenderPass = VK_NULL_HANDLE;
        EXPECT_THROW(VulkanRenderer { init }, std::invalid_argument);
    }

    TEST_F(VulkanRendererTest, InitCreatesDescriptorPool)
    {
        auto renderer = std::make_unique<VulkanRenderer>(MakeInit());

        VulkanRenderer* rendererPtr = renderer.get();
        EXPECT_FALSE(rendererPtr->IsInitialized());
        EXPECT_EQ(rendererPtr->GetDescriptorPool(), VK_NULL_HANDLE);

        const UIManager manager { std::move(renderer) };
        EXPECT_TRUE(rendererPtr->IsInitialized());
        EXPECT_NE(rendererPtr->GetDescriptorPool(), VK_NULL_HANDLE);
        EXPECT_EQ(rendererPtr->GetName(), "Vulkan");
    }

    TEST_F(VulkanRendererTest, RenderWithoutCommandBufferThrows)
    {
        UIManager manager { std::make_unique<VulkanRenderer>(MakeInit()) };
        EXPECT_THROW(manager.Render(), std::logic_error);
    }

    TEST_F(VulkanRendererTest, CommandBufferIsUsedForOneFrameOnly)
    {
        auto renderer = std::make_unique<VulkanRenderer>(MakeInit());
        VulkanRenderer& rendererRef = *renderer;
        UIManager manager { std::move(renderer) };

        RenderFrame(manager, rendererRef);
        EXPECT_THROW(manager.Render(), std::logic_error);
    }

    TEST_F(VulkanRendererTest, DrawsWindowIntoFramebuffer)
    {
        auto renderer = std::make_unique<VulkanRenderer>(MakeInit());
        VulkanRenderer& rendererRef = *renderer;
        UIManager manager { std::move(renderer) };

        ImGui::GetStyle().Colors[ImGuiCol_WindowBg] =
            ImVec4 { 1.0f, 0.0f, 0.0f, 1.0f };

        const auto panel =
            manager.GetCanvas()
                .CreatePanel<TestSupport::ContentPanel<Panels::WindowPanel>>(
                    "Red");

        panel->SetPosition({ 20.0f, 20.0f });
        panel->SetSize({ 160.0f, 120.0f });

        RenderFrame(manager, rendererRef);
        RenderFrame(manager, rendererRef);

        const TestSupport::Rgba8 inside = m_vulkan.Pixel(100, 100);
        EXPECT_EQ(inside.R, 255);
        EXPECT_EQ(inside.G, 0);
        EXPECT_EQ(inside.B, 0);

        const TestSupport::Rgba8 outside = m_vulkan.Pixel(300, 220);
        EXPECT_EQ(outside.R, 0);
        EXPECT_EQ(outside.G, 0);
        EXPECT_EQ(outside.B, 0);
    }

    TEST_F(VulkanRendererTest, LoadedFontIsUploadedBeforeNextFrame)
    {
        auto renderer = std::make_unique<VulkanRenderer>(MakeInit());
        VulkanRenderer& rendererRef = *renderer;
        UIManager manager { std::move(renderer) };

        manager.GetCanvas()
            .CreatePanel<TestSupport::ContentPanel<Panels::WindowPanel>>("Text")
            ->SetContent([] { ImGui::TextUnformatted("Hello, Vulkan"); });

        RenderFrame(manager, rendererRef);
        const auto fonts = std::filesystem::path(UI_TEST_FONTS_DIR);

        ASSERT_TRUE(
            manager.LoadFont("roboto", fonts / "Roboto-Medium.ttf", 20.0f));
        ASSERT_TRUE(manager.UseFont("roboto"));

        RenderFrame(manager, rendererRef);

        EXPECT_FLOAT_EQ(ImGui::GetFontSize(), 20.0f);
    }

    TEST_F(VulkanRendererTest, SetMinImageCountRecreatesBackend)
    {
        auto renderer = std::make_unique<VulkanRenderer>(MakeInit());
        VulkanRenderer& rendererRef = *renderer;
        UIManager manager { std::move(renderer) };

        manager.GetCanvas()
            .CreatePanel<TestSupport::ContentPanel<Panels::WindowPanel>>("Text")
            ->SetContent(
                [] { ImGui::TextUnformatted("Swap chain recreated"); });

        RenderFrame(manager, rendererRef);

        EXPECT_THROW(rendererRef.SetMinImageCount(1), std::invalid_argument);

        EXPECT_NO_THROW(
            rendererRef.SetMinImageCount(3)); // As after a swap chain rebuild.

        EXPECT_NO_THROW(
            rendererRef.SetMinImageCount(3)); // Unchanged: nothing to do.

        EXPECT_TRUE(rendererRef.IsInitialized());

        RenderFrame(manager, rendererRef);
        RenderFrame(manager, rendererRef);
        EXPECT_GT(ImGui::GetDrawData()->TotalVtxCount, 0);
    }
} // namespace UI::Renderers

