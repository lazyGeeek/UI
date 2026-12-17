#include "ui/renderers/vulkan_renderer.hpp"

#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_vulkan.h>
#include <imgui.h>

#include <algorithm>
#include <array>
#include <format>
#include <stdexcept>

namespace UI::Renderers
{
    namespace
    {
        void checkVkResult(VkResult result)
        {
            if (result < 0)
                throw std::runtime_error(
                    std::format("VulkanRenderer: Vulkan error {}",
                                static_cast<int>(result)));
        }

        void validate(const VulkanRendererInit& init)
        {
            if (init.Window == nullptr)
                throw std::invalid_argument(
                    "VulkanRenderer: Window must not be null");

            if (init.Instance == VK_NULL_HANDLE)
                throw std::invalid_argument(
                    "VulkanRenderer: Instance must not be null");

            if (init.PhysicalDevice == VK_NULL_HANDLE)
                throw std::invalid_argument(
                    "VulkanRenderer: PhysicalDevice must not be null");

            if (init.Device == VK_NULL_HANDLE)
                throw std::invalid_argument(
                    "VulkanRenderer: Device must not be null");

            if (init.Queue == VK_NULL_HANDLE)
                throw std::invalid_argument(
                    "VulkanRenderer: Queue must not be null");

            if (init.RenderPass == VK_NULL_HANDLE)
                throw std::invalid_argument(
                    "VulkanRenderer: RenderPass must not be null");

            if (init.MinImageCount < 2)
                throw std::invalid_argument(
                    "VulkanRenderer: MinImageCount must be at least 2");

            if (init.ImageCount < init.MinImageCount)
                throw std::invalid_argument("VulkanRenderer: ImageCount must "
                                            "be at least MinImageCount");

            if (init.MaxTextureDescriptors == 0)
                throw std::invalid_argument(
                    "VulkanRenderer: MaxTextureDescriptors must be positive");
        }
    } // namespace

    VulkanRenderer::VulkanRenderer(const VulkanRendererInit& init)
        : m_init(init)
    {
        validate(m_init);
    }

    VulkanRenderer::~VulkanRenderer()
    {
        Shutdown();
    }

    void VulkanRenderer::Init()
    {
        if (m_initialized)
            return;

        initPlatformBackend();

        try {
            createDescriptorPool();
            initVulkanBackend();
        } catch (...) {
            Shutdown();
            throw;
        }
    }

    void VulkanRenderer::initPlatformBackend()
    {
        if (!ImGui_ImplGlfw_InitForVulkan(m_init.Window,
                                          m_init.InstallCallbacks))
            throw std::runtime_error(
                "VulkanRenderer: failed to initialize the ImGui GLFW backend");

        m_platformInitialized = true;
    }

    void VulkanRenderer::initVulkanBackend()
    {
        ImGui_ImplVulkan_InitInfo info {
            .Instance = m_init.Instance,
            .PhysicalDevice = m_init.PhysicalDevice,
            .Device = m_init.Device,
            .QueueFamily = m_init.QueueFamily,
            .Queue = m_init.Queue,
            .PipelineCache = m_init.PipelineCache,
            .DescriptorPool = m_descriptorPool,
            .Subpass = m_init.Subpass,
            .MinImageCount = m_init.MinImageCount,
            .ImageCount = m_init.ImageCount,
            .MSAASamples = m_init.MSAASamples,
            .UseDynamicRendering = false,
            .ColorAttachmentFormat = VK_FORMAT_UNDEFINED,
            .Allocator = m_init.Allocator,
            .CheckVkResultFn = checkVkResult,
            .MinAllocationSize = 0,
        };

        if (!ImGui_ImplVulkan_Init(&info, m_init.RenderPass))
            throw std::runtime_error("VulkanRenderer: failed to initialize the "
                                     "ImGui Vulkan backend");

        m_initialized = true;
    }

    void VulkanRenderer::Shutdown()
    {
        if (m_initialized || m_descriptorPool != VK_NULL_HANDLE) {
            vkDeviceWaitIdle(m_init.Device);
        }

        if (m_initialized)
            ImGui_ImplVulkan_Shutdown();

        if (m_platformInitialized)
            ImGui_ImplGlfw_Shutdown();

        destroyDescriptorPool();

        m_commandBuffer = VK_NULL_HANDLE;
        m_initialized = false;
        m_platformInitialized = false;
    }

    void VulkanRenderer::NewFrame()
    {
        ImGui_ImplVulkan_NewFrame();
        ImGui_ImplGlfw_NewFrame();
    }

    void VulkanRenderer::RenderDrawData(ImDrawData* drawData)
    {
        if (m_commandBuffer == VK_NULL_HANDLE)
            throw std::logic_error("VulkanRenderer: call SetCommandBuffer() "
                                   "before rendering a frame");

        if (drawData != nullptr)
            ImGui_ImplVulkan_RenderDrawData(drawData, m_commandBuffer);

        m_commandBuffer = VK_NULL_HANDLE;
    }

    void VulkanRenderer::ReloadFonts()
    {
        if (!m_initialized)
            return;

        checkVkResult(vkDeviceWaitIdle(m_init.Device));

        if (!ImGui_ImplVulkan_CreateFontsTexture())
            throw std::runtime_error(
                "VulkanRenderer: failed to upload the font texture");
    }

    void VulkanRenderer::SetCommandBuffer(VkCommandBuffer commandBuffer)
    {
        m_commandBuffer = commandBuffer;
    }

    void VulkanRenderer::SetMinImageCount(uint32_t minImageCount)
    {
        if (minImageCount < 2)
            throw std::invalid_argument(
                "VulkanRenderer: MinImageCount must be at least 2");

        if (minImageCount == m_init.MinImageCount)
            return;

        m_init.MinImageCount = minImageCount;
        m_init.ImageCount = std::max(m_init.ImageCount, minImageCount);

        if (!m_initialized)
            return;

        checkVkResult(vkDeviceWaitIdle(m_init.Device));
        ImGui_ImplVulkan_Shutdown();
        m_initialized = false;
        ImGui_ImplGlfw_Shutdown();
        m_platformInitialized = false;

        try {
            initPlatformBackend();
            initVulkanBackend();
        } catch (...) {
            Shutdown();
            throw;
        }
    }

    bool VulkanRenderer::IsInitialized() const
    {
        return m_initialized;
    }

    std::string_view VulkanRenderer::GetName() const
    {
        return "Vulkan";
    }

    VkDescriptorPool VulkanRenderer::GetDescriptorPool() const
    {
        return m_descriptorPool;
    }

    void VulkanRenderer::createDescriptorPool()
    {
        const std::array poolSizes {
            VkDescriptorPoolSize {
                .type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
                .descriptorCount = m_init.MaxTextureDescriptors,
            },
        };

        const VkDescriptorPoolCreateInfo poolInfo {
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
            .pNext = nullptr,
            .flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT,
            .maxSets = m_init.MaxTextureDescriptors,
            .poolSizeCount = static_cast<uint32_t>(poolSizes.size()),
            .pPoolSizes = poolSizes.data(),
        };

        checkVkResult(vkCreateDescriptorPool(
            m_init.Device, &poolInfo, m_init.Allocator, &m_descriptorPool));
    }

    void VulkanRenderer::destroyDescriptorPool()
    {
        if (m_descriptorPool == VK_NULL_HANDLE)
            return;

        vkDestroyDescriptorPool(m_init.Device, m_descriptorPool,
                                m_init.Allocator);

        m_descriptorPool = VK_NULL_HANDLE;
    }
} // namespace UI::Renderers

