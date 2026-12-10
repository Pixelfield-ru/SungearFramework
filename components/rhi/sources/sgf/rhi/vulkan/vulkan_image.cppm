//
// Created by stuka on 14.09.2026.
//

module;
#include <vulkan/vulkan.h>

export module sgf.rhi:vulkan.vulkan_image;

import std;
import :vulkan.vulkan_image_view;
import :image;

export namespace sgf::rhi
{
    struct VulkanImage final : IImage
    {
        friend struct VulkanLogicalDevice;
        friend struct VulkanImageView;
        friend struct VulkanCommandBuffer;

        VulkanImage() = default;
        VulkanImage(VkImage handle) noexcept;
        VulkanImage(const VulkanImage&) = delete;
        VulkanImage(VulkanImage&&) noexcept;
        ~VulkanImage() noexcept override;

        [[nodiscard]] std::error_code update(const ImageUpdateInfo& update_info) noexcept override;

        [[nodiscard]] IImageView const *const view() const noexcept override;
        [[nodiscard]] IImageView *const view() noexcept override;

        [[nodiscard]] bool valid() const noexcept override;

        VulkanImage& operator=(const VulkanImage&) = delete;
        VulkanImage& operator=(VulkanImage&&) noexcept;

    private:
        const VulkanContext* context_ {};
        VulkanLogicalDevice* logical_device_ {};

        VkImage handle_ = VK_NULL_HANDLE;
        VkDeviceMemory memory_ = VK_NULL_HANDLE;
        VulkanImageView view_;
        bool owns_image_ = true;

        void destroy() noexcept override;
        [[nodiscard]] std::error_code create(const ImageCreateInfo& create_info) noexcept override;
    };
}
