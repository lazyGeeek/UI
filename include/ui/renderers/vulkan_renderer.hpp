#pragma once

#ifndef UI_USE_VULKAN
#error "UI is built with OpenGL; reconfigure with -DUI_USE_VULKAN=ON"
#endif

#include "ui/platform.hpp"
#include "ui/renderers/renderer.hpp"

#include <vulkan/vulkan.h>

#include <cstdint>
#include <string_view>

namespace UI::Renderers
{
    struct VulkanRendererInit
    {
        // A GLFWwindow* or an SDL_Window*, depending on UI_PLATFORM.
        Platform::NativeWindow* Window = nullptr;

        // The instance's Vulkan API version (VkApplicationInfo::apiVersion);
        // 0 lets ImGui assume the header's version.
        uint32_t ApiVersion = 0;
        VkInstance Instance = VK_NULL_HANDLE;
        VkPhysicalDevice PhysicalDevice = VK_NULL_HANDLE;
        VkDevice Device = VK_NULL_HANDLE;
        uint32_t QueueFamily = 0;
        VkQueue Queue = VK_NULL_HANDLE;

        VkRenderPass RenderPass = VK_NULL_HANDLE;
        uint32_t Subpass = 0;

        uint32_t MinImageCount = 2;
        uint32_t ImageCount = 2;

        VkSampleCountFlagBits MSAASamples = VK_SAMPLE_COUNT_1_BIT;
        VkPipelineCache PipelineCache = VK_NULL_HANDLE;
        const VkAllocationCallbacks* Allocator = nullptr;

        uint32_t MaxTextureDescriptors = 64;

        bool InstallCallbacks = true;
    };

    class VulkanRenderer final : public IRenderer
    {
    public:
        explicit VulkanRenderer(const VulkanRendererInit& init);
        ~VulkanRenderer() override;

        void Init() override;
        void Shutdown() override;
        void NewFrame() override;

        void RenderDrawData(ImDrawData* drawData) override;

        void ReloadFonts() override;

        void SetCommandBuffer(VkCommandBuffer commandBuffer);

        void SetMinImageCount(uint32_t minImageCount);

        [[nodiscard]] bool IsInitialized() const override;
        [[nodiscard]] std::string_view GetName() const override;
        [[nodiscard]] VkDescriptorPool GetDescriptorPool() const;

    private:
        void initPlatformBackend();
        void initVulkanBackend();
        void createDescriptorPool();
        void destroyDescriptorPool();

        VulkanRendererInit m_init;
        VkDescriptorPool m_descriptorPool = VK_NULL_HANDLE;
        VkCommandBuffer m_commandBuffer = VK_NULL_HANDLE;
        bool m_platformInitialized = false;
        bool m_initialized = false;
    };
} // namespace UI::Renderers

