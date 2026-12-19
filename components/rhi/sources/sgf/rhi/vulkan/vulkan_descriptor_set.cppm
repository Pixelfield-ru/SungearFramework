//
// Created by stuka on 06.10.2026.
//

module;
#include <vulkan/vulkan.h>

export module sgf.rhi:vulkan.vulkan_descriptor_set;

import std;
import :descriptor_set;

export namespace sgf::rhi
{
    struct VulkanContext;

    struct VulkanDescriptorSet final : IDescriptorSet
    {
        friend struct VulkanLogicalDevice;
        friend struct VulkanCommandBuffer;

        VulkanDescriptorSet() noexcept = default;
        VulkanDescriptorSet(const VulkanDescriptorSet&) noexcept = delete;
        VulkanDescriptorSet(VulkanDescriptorSet&& other) noexcept;
        ~VulkanDescriptorSet() noexcept override;

        void update(std::span<DescriptorInfo> descriptors) noexcept override;

        VulkanDescriptorSet& operator=(const VulkanDescriptorSet&) noexcept = delete;
        VulkanDescriptorSet& operator=(VulkanDescriptorSet&& other) noexcept;

    private:
        const VulkanContext* context_ {};
        VulkanLogicalDevice* logical_device_ {};

        /// Owner pool.
        VkDescriptorPool pool_ = VK_NULL_HANDLE;

        VkDescriptorSet handle_ = VK_NULL_HANDLE;

        void destroy() override;
        [[nodiscard]] std::error_code create(const DescriptorSetCreateInfo& create_info) override;
    };
}
