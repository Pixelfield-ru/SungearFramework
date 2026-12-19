//
// Created by stuka on 11.10.2026.
//

module;
#include <vulkan/vulkan_core.h>

export module sgf.rhi:vulkan.vulkan_sampler;

import std;
import :sampler;

export namespace sgf::rhi
{
    struct VulkanContext;

    struct VulkanSampler final : ISampler
    {
        friend struct VulkanLogicalDevice;
        friend struct VulkanDescriptorSet;

        VulkanSampler() noexcept = default;
        VulkanSampler(const VulkanSampler&) = delete;
        VulkanSampler(VulkanSampler&& other) noexcept;
        ~VulkanSampler() noexcept override;

        VulkanSampler& operator=(const VulkanSampler&) = delete;
        VulkanSampler& operator=(VulkanSampler&& other) noexcept;

    private:
        const VulkanContext* context_ {};
        const VulkanLogicalDevice* logical_device_ {};

        VkSampler handle_ = VK_NULL_HANDLE;

        void destroy() noexcept override;
        [[nodiscard]] std::error_code create(const SamplerCreateInfo& create_info) override;
    };
}
