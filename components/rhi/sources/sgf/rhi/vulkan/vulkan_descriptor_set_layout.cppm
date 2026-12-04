//
// Created by stuka on 30.11.2026.
//

module;
#include <vulkan/vulkan.h>

export module sgf.rhi:vulkan.vulkan_descriptor_set_layout;

import std;
import :descriptor_set_layout;

export namespace sgf::rhi
{
    struct VulkanContext;
    struct VulkanLogicalDevice;

    struct VulkanDescriptorSetLayout final : IDescriptorSetLayout
    {
        friend struct VulkanLogicalDevice;
        friend struct VulkanDescriptorSet;
        friend struct VulkanPipelineState;

        VulkanDescriptorSetLayout() noexcept = default;
        VulkanDescriptorSetLayout(const VulkanDescriptorSetLayout&) = delete;
        VulkanDescriptorSetLayout(VulkanDescriptorSetLayout&& other) noexcept;
        ~VulkanDescriptorSetLayout() noexcept override;

        VulkanDescriptorSetLayout& operator=(const VulkanDescriptorSetLayout&) = delete;
        VulkanDescriptorSetLayout& operator=(VulkanDescriptorSetLayout&& other) noexcept;

    private:
        const VulkanContext* context_ {};
        const VulkanLogicalDevice* logical_device_ {};

        VkDescriptorSetLayout handle_ = VK_NULL_HANDLE;

        void destroy() override;
        [[nodiscard]] std::error_code create(const DescriptorSetLayoutCreateInfo& create_info) override;
    };
}
