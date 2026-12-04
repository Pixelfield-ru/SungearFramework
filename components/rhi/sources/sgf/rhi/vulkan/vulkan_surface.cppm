//
// Created by stuka on 17.11.2026.
//

module;
#include <vulkan/vulkan_core.h>

export module sgf.rhi:vulkan.vulkan_surface;

import std;
import :surface;

export namespace sgf::rhi
{
    struct VulkanContext;
    struct VulkanPhysicalDevice;
    struct VulkanSwapchain;

    struct VulkanSurface final : ISurface
    {
        friend struct VulkanContext;
        friend struct VulkanPhysicalDevice;
        friend struct VulkanSwapchain;

        VulkanSurface() noexcept = default;
        VulkanSurface(const VulkanSurface&) = delete;
        VulkanSurface(VulkanSurface&& other) noexcept;
        ~VulkanSurface() noexcept override;

        VulkanSurface& operator=(const VulkanSurface&) = delete;
        VulkanSurface& operator=(VulkanSurface&& other) noexcept;

    private:
        const VulkanContext* context_ {};

        VkSurfaceKHR handle_ {};

        void destroy() override;
        [[nodiscard]] std::error_code create(const SurfaceCreateInfo& create_info) override;
    };
}
