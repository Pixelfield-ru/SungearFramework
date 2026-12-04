//
// Created by stuka on 20.09.2026.
//

module;
#include <vulkan/vulkan_core.h>

export module sgf.rhi:vulkan.vulkan_framebuffer;

import std;
import :framebuffer;

export namespace sgf::rhi
{
    struct VulkanContext;

    struct VulkanFramebuffer final : IFramebuffer
    {
        friend struct VulkanLogicalDevice;
        friend struct VulkanCommandBuffer;

        VulkanFramebuffer() noexcept = default;
        VulkanFramebuffer(const VulkanFramebuffer&) = delete;
        VulkanFramebuffer(VulkanFramebuffer&& other) noexcept;
        ~VulkanFramebuffer() override;

        VulkanFramebuffer& operator=(const VulkanFramebuffer&) = delete;
        VulkanFramebuffer& operator=(VulkanFramebuffer&& other) noexcept;

    private:
        const VulkanContext* context_ {};
        const VulkanLogicalDevice* logical_device_ {};

        VkFramebuffer handle_ {};

        void destroy() noexcept override;
        [[nodiscard]] std::error_code create(const FramebufferCreateInfo& create_info) noexcept override;
    };
}
