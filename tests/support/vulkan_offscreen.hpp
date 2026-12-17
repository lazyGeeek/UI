#pragma once

#include <vulkan/vulkan.h>

#include <cstdint>
#include <cstring>
#include <functional>
#include <optional>
#include <string_view>
#include <vector>

namespace UI::TestSupport
{
    struct Rgba8
    {
        std::uint8_t R = 0;
        std::uint8_t G = 0;
        std::uint8_t B = 0;
        std::uint8_t A = 0;
    };

    class VulkanOffscreen
    {
    public:
        static constexpr std::uint32_t Width = 320;
        static constexpr std::uint32_t Height = 240;
        static constexpr VkFormat Format = VK_FORMAT_R8G8B8A8_UNORM;

        VulkanOffscreen() = default;
        ~VulkanOffscreen()
        {
            destroy();
        }

        VulkanOffscreen(const VulkanOffscreen&) = delete;
        VulkanOffscreen(VulkanOffscreen&&) = delete;
        VulkanOffscreen& operator=(const VulkanOffscreen&) = delete;
        VulkanOffscreen& operator=(VulkanOffscreen&&) = delete;

        std::string_view Create()
        {
            if (!createInstance())
                return "no Vulkan instance";

            if (!pickPhysicalDevice())
                return "no Vulkan device with a graphics queue";

            if (!createDevice())
                return "could not create a Vulkan device";

            if (!createRenderPass() || !createTarget() || !createReadback() ||
                !createCommands())
                return "could not create offscreen resources";

            return {};
        }

        VkResult Render(const std::function<void(VkCommandBuffer)>& draw)
        {
            if (VkResult result = vkResetFences(Device, 1, &m_fence);
                result != VK_SUCCESS)
                return result;

            if (VkResult result = vkResetCommandBuffer(CommandBuffer, 0);
                result != VK_SUCCESS)
                return result;

            const VkCommandBufferBeginInfo beginInfo {
                .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
                .pNext = nullptr,
                .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
                .pInheritanceInfo = nullptr,
            };

            if (VkResult result =
                    vkBeginCommandBuffer(CommandBuffer, &beginInfo);
                result != VK_SUCCESS)
                return result;

            const VkClearValue clear { .color = { .float32 = { 0.0f, 0.0f, 0.0f,
                                                               1.0f } } };

            const VkRenderPassBeginInfo passInfo {
                .sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
                .pNext = nullptr,
                .renderPass = RenderPass,
                .framebuffer = m_framebuffer,
                .renderArea = { .offset = { .x = 0, .y = 0 },
                                .extent = { .width = Width,
                                            .height = Height } },
                .clearValueCount = 1,
                .pClearValues = &clear,
            };

            vkCmdBeginRenderPass(CommandBuffer, &passInfo,
                                 VK_SUBPASS_CONTENTS_INLINE);

            draw(CommandBuffer);
            vkCmdEndRenderPass(CommandBuffer);

            const VkBufferImageCopy region {
                .bufferOffset = 0,
                .bufferRowLength = 0,
                .bufferImageHeight = 0,
                .imageSubresource = { .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                                      .mipLevel = 0,
                                      .baseArrayLayer = 0,
                                      .layerCount = 1 },
                .imageOffset = { .x = 0, .y = 0, .z = 0 },
                .imageExtent = { .width = Width, .height = Height, .depth = 1 },
            };

            vkCmdCopyImageToBuffer(CommandBuffer, m_image,
                                   VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                                   m_readback, 1, &region);

            if (VkResult result = vkEndCommandBuffer(CommandBuffer);
                result != VK_SUCCESS)
                return result;

            const VkSubmitInfo submitInfo {
                .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
                .pNext = nullptr,
                .waitSemaphoreCount = 0,
                .pWaitSemaphores = nullptr,
                .pWaitDstStageMask = nullptr,
                .commandBufferCount = 1,
                .pCommandBuffers = &CommandBuffer,
                .signalSemaphoreCount = 0,
                .pSignalSemaphores = nullptr,
            };

            if (VkResult result = vkQueueSubmit(Queue, 1, &submitInfo, m_fence);
                result != VK_SUCCESS)
                return result;

            return vkWaitForFences(Device, 1, &m_fence, VK_TRUE, UINT64_MAX);
        }

        [[nodiscard]] Rgba8 Pixel(std::uint32_t x, std::uint32_t y) const
        {
            Rgba8 pixel;
            const auto* bytes = static_cast<const std::uint8_t*>(m_mapped);
            std::memcpy(&pixel,
                        bytes +
                            ((static_cast<std::size_t>(y) * Width) + x) * 4U,
                        sizeof(pixel));
            return pixel;
        }

        VkInstance Instance = VK_NULL_HANDLE;
        VkPhysicalDevice PhysicalDevice = VK_NULL_HANDLE;
        VkDevice Device = VK_NULL_HANDLE;
        std::uint32_t QueueFamily = 0;
        VkQueue Queue = VK_NULL_HANDLE;
        VkRenderPass RenderPass = VK_NULL_HANDLE;
        VkCommandBuffer CommandBuffer = VK_NULL_HANDLE;

    private:
        bool createInstance()
        {
            const VkApplicationInfo appInfo {
                .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
                .pNext = nullptr,
                .pApplicationName = "UITests",
                .applicationVersion = 1,
                .pEngineName = "UI",
                .engineVersion = 1,
                .apiVersion = VK_API_VERSION_1_1,
            };

            const VkInstanceCreateInfo createInfo {
                .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
                .pNext = nullptr,
                .flags = 0,
                .pApplicationInfo = &appInfo,
                .enabledLayerCount = 0,
                .ppEnabledLayerNames = nullptr,
                .enabledExtensionCount = 0,
                .ppEnabledExtensionNames = nullptr,
            };

            return vkCreateInstance(&createInfo, nullptr, &Instance) ==
                   VK_SUCCESS;
        }

        bool pickPhysicalDevice()
        {
            std::uint32_t count = 0;
            if (vkEnumeratePhysicalDevices(Instance, &count, nullptr) !=
                    VK_SUCCESS ||
                count == 0)
                return false;

            std::vector<VkPhysicalDevice> devices(count);

            if (vkEnumeratePhysicalDevices(Instance, &count, devices.data()) !=
                VK_SUCCESS)
                return false;

            for (VkPhysicalDevice device : devices) {
                std::uint32_t familyCount = 0;
                vkGetPhysicalDeviceQueueFamilyProperties(device, &familyCount,
                                                         nullptr);
                std::vector<VkQueueFamilyProperties> families(familyCount);
                vkGetPhysicalDeviceQueueFamilyProperties(device, &familyCount,
                                                         families.data());

                for (std::uint32_t index = 0; index < familyCount; ++index) {
                    if ((families[index].queueFlags & VK_QUEUE_GRAPHICS_BIT) !=
                        0) {
                        PhysicalDevice = device;
                        QueueFamily = index;
                        return true;
                    }
                }
            }

            return false;
        }

        bool createDevice()
        {
            const float priority = 1.0f;

            const VkDeviceQueueCreateInfo queueInfo {
                .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
                .pNext = nullptr,
                .flags = 0,
                .queueFamilyIndex = QueueFamily,
                .queueCount = 1,
                .pQueuePriorities = &priority,
            };

            const VkDeviceCreateInfo createInfo {
                .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
                .pNext = nullptr,
                .flags = 0,
                .queueCreateInfoCount = 1,
                .pQueueCreateInfos = &queueInfo,
                .enabledLayerCount = 0,
                .ppEnabledLayerNames = nullptr,
                .enabledExtensionCount = 0,
                .ppEnabledExtensionNames = nullptr,
                .pEnabledFeatures = nullptr,
            };

            if (vkCreateDevice(PhysicalDevice, &createInfo, nullptr, &Device) !=
                VK_SUCCESS)
                return false;

            vkGetDeviceQueue(Device, QueueFamily, 0, &Queue);

            return true;
        }

        bool createRenderPass()
        {
            const VkAttachmentDescription attachment {
                .flags = 0,
                .format = Format,
                .samples = VK_SAMPLE_COUNT_1_BIT,
                .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
                .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
                .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE,
                .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
                .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
                .finalLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
            };

            const VkAttachmentReference colorRef {
                .attachment = 0,
                .layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
            };

            const VkSubpassDescription subpass {
                .flags = 0,
                .pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS,
                .inputAttachmentCount = 0,
                .pInputAttachments = nullptr,
                .colorAttachmentCount = 1,
                .pColorAttachments = &colorRef,
                .pResolveAttachments = nullptr,
                .pDepthStencilAttachment = nullptr,
                .preserveAttachmentCount = 0,
                .pPreserveAttachments = nullptr,
            };

            const VkSubpassDependency dependency {
                .srcSubpass = 0,
                .dstSubpass = VK_SUBPASS_EXTERNAL,
                .srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
                .dstStageMask = VK_PIPELINE_STAGE_TRANSFER_BIT,
                .srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
                .dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT,
                .dependencyFlags = 0,
            };

            const VkRenderPassCreateInfo createInfo {
                .sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO,
                .pNext = nullptr,
                .flags = 0,
                .attachmentCount = 1,
                .pAttachments = &attachment,
                .subpassCount = 1,
                .pSubpasses = &subpass,
                .dependencyCount = 1,
                .pDependencies = &dependency,
            };

            return vkCreateRenderPass(Device, &createInfo, nullptr,
                                      &RenderPass) == VK_SUCCESS;
        }

        [[nodiscard]] std::optional<std::uint32_t>
        findMemoryType(const VkMemoryRequirements& requirements,
                       VkMemoryPropertyFlags properties) const
        {
            const std::uint32_t typeBits = requirements.memoryTypeBits;
            VkPhysicalDeviceMemoryProperties memory {};
            vkGetPhysicalDeviceMemoryProperties(PhysicalDevice, &memory);

            for (std::uint32_t index = 0; index < memory.memoryTypeCount;
                 ++index) {
                const bool allowed = (typeBits & (1U << index)) != 0;
                if (allowed && (memory.memoryTypes[index].propertyFlags &
                                properties) == properties)
                    return index;
            }

            return std::nullopt;
        }

        bool allocate(const VkMemoryRequirements& requirements,
                      VkMemoryPropertyFlags properties,
                      VkDeviceMemory& memory) const
        {
            const std::optional<std::uint32_t> type =
                findMemoryType(requirements, properties);

            if (!type)
                return false;

            const VkMemoryAllocateInfo allocateInfo {
                .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
                .pNext = nullptr,
                .allocationSize = requirements.size,
                .memoryTypeIndex = *type,
            };

            return vkAllocateMemory(Device, &allocateInfo, nullptr, &memory) ==
                   VK_SUCCESS;
        }

        bool createTarget()
        {
            const VkImageCreateInfo imageInfo {
                .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
                .pNext = nullptr,
                .flags = 0,
                .imageType = VK_IMAGE_TYPE_2D,
                .format = Format,
                .extent = { .width = Width, .height = Height, .depth = 1 },
                .mipLevels = 1,
                .arrayLayers = 1,
                .samples = VK_SAMPLE_COUNT_1_BIT,
                .tiling = VK_IMAGE_TILING_OPTIMAL,
                .usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
                         VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
                .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
                .queueFamilyIndexCount = 0,
                .pQueueFamilyIndices = nullptr,
                .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
            };

            if (vkCreateImage(Device, &imageInfo, nullptr, &m_image) !=
                VK_SUCCESS)
                return false;

            VkMemoryRequirements requirements {};
            vkGetImageMemoryRequirements(Device, m_image, &requirements);

            if (!allocate(requirements, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                          m_imageMemory) ||
                vkBindImageMemory(Device, m_image, m_imageMemory, 0) !=
                    VK_SUCCESS)
                return false;

            const VkImageViewCreateInfo viewInfo {
                .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
                .pNext = nullptr,
                .flags = 0,
                .image = m_image,
                .viewType = VK_IMAGE_VIEW_TYPE_2D,
                .format = Format,
                .components = { .r = VK_COMPONENT_SWIZZLE_IDENTITY,
                                .g = VK_COMPONENT_SWIZZLE_IDENTITY,
                                .b = VK_COMPONENT_SWIZZLE_IDENTITY,
                                .a = VK_COMPONENT_SWIZZLE_IDENTITY },
                .subresourceRange = { .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                                      .baseMipLevel = 0,
                                      .levelCount = 1,
                                      .baseArrayLayer = 0,
                                      .layerCount = 1 },
            };

            if (vkCreateImageView(Device, &viewInfo, nullptr, &m_imageView) !=
                VK_SUCCESS)
                return false;

            const VkFramebufferCreateInfo framebufferInfo {
                .sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,
                .pNext = nullptr,
                .flags = 0,
                .renderPass = RenderPass,
                .attachmentCount = 1,
                .pAttachments = &m_imageView,
                .width = Width,
                .height = Height,
                .layers = 1,
            };

            return vkCreateFramebuffer(Device, &framebufferInfo, nullptr,
                                       &m_framebuffer) == VK_SUCCESS;
        }

        bool createReadback()
        {
            const VkBufferCreateInfo bufferInfo {
                .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
                .pNext = nullptr,
                .flags = 0,
                .size = static_cast<VkDeviceSize>(Width) * Height * 4U,
                .usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
                .queueFamilyIndexCount = 0,
                .pQueueFamilyIndices = nullptr,
            };

            if (vkCreateBuffer(Device, &bufferInfo, nullptr, &m_readback) !=
                VK_SUCCESS)
                return false;

            VkMemoryRequirements requirements {};
            vkGetBufferMemoryRequirements(Device, m_readback, &requirements);

            return allocate(requirements,
                            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                            m_readbackMemory) &&
                   vkBindBufferMemory(Device, m_readback, m_readbackMemory,
                                      0) == VK_SUCCESS &&
                   vkMapMemory(Device, m_readbackMemory, 0, VK_WHOLE_SIZE, 0,
                               &m_mapped) == VK_SUCCESS;
        }

        bool createCommands()
        {
            const VkCommandPoolCreateInfo poolInfo {
                .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
                .pNext = nullptr,
                .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
                .queueFamilyIndex = QueueFamily,
            };

            if (vkCreateCommandPool(Device, &poolInfo, nullptr,
                                    &m_commandPool) != VK_SUCCESS)
                return false;

            const VkCommandBufferAllocateInfo allocateInfo {
                .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
                .pNext = nullptr,
                .commandPool = m_commandPool,
                .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
                .commandBufferCount = 1,
            };

            if (vkAllocateCommandBuffers(Device, &allocateInfo,
                                         &CommandBuffer) != VK_SUCCESS)
                return false;

            const VkFenceCreateInfo fenceInfo {
                .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
                .pNext = nullptr,
                .flags = 0,
            };

            return vkCreateFence(Device, &fenceInfo, nullptr, &m_fence) ==
                   VK_SUCCESS;
        }

        void destroy()
        {
            if (Device != VK_NULL_HANDLE) {
                vkDeviceWaitIdle(Device);
                vkDestroyFence(Device, m_fence, nullptr);
                vkDestroyCommandPool(Device, m_commandPool, nullptr);
                vkDestroyBuffer(Device, m_readback, nullptr);
                vkFreeMemory(Device, m_readbackMemory, nullptr); // Unmaps too.
                vkDestroyFramebuffer(Device, m_framebuffer, nullptr);
                vkDestroyImageView(Device, m_imageView, nullptr);
                vkDestroyImage(Device, m_image, nullptr);
                vkFreeMemory(Device, m_imageMemory, nullptr);
                vkDestroyRenderPass(Device, RenderPass, nullptr);
                vkDestroyDevice(Device, nullptr);
            }

            if (Instance != VK_NULL_HANDLE)
                vkDestroyInstance(Instance, nullptr);
        }

        VkImage m_image = VK_NULL_HANDLE;
        VkDeviceMemory m_imageMemory = VK_NULL_HANDLE;
        VkImageView m_imageView = VK_NULL_HANDLE;
        VkFramebuffer m_framebuffer = VK_NULL_HANDLE;
        VkBuffer m_readback = VK_NULL_HANDLE;
        VkDeviceMemory m_readbackMemory = VK_NULL_HANDLE;
        void* m_mapped = nullptr;
        VkCommandPool m_commandPool = VK_NULL_HANDLE;
        VkFence m_fence = VK_NULL_HANDLE;
    };
} // namespace UI::TestSupport

