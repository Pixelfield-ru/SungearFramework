//
// Created by stuka on 30.11.2026.
//

#include "sgf/rhi/vulkan/vulkan_descriptor_set_layout.h"

#include "sgf/rhi/vulkan/vulkan_context.h"
#include "sgf/rhi/vulkan/vulkan_errors.h"
#include "sgf/rhi/vulkan/vulkan_logical_device.h"
#include "sgf/rhi/vulkan/vulkan_types.h"

sgf::rhi::VulkanDescriptorSetLayout::VulkanDescriptorSetLayout(VulkanDescriptorSetLayout&& other) noexcept :
    context_(std::exchange(other.context_, {})),
    logical_device_(std::exchange(other.logical_device_, {})),
    handle_(std::exchange(other.handle_, VK_NULL_HANDLE))
{
}

sgf::rhi::VulkanDescriptorSetLayout::~VulkanDescriptorSetLayout() noexcept
{
    destroy();
}

sgf::rhi::VulkanDescriptorSetLayout& sgf::rhi::VulkanDescriptorSetLayout::operator=(VulkanDescriptorSetLayout&& other) noexcept
{
    if(std::addressof(other) == this) return *this;

    destroy();

    context_ = std::exchange(other.context_, {});
    logical_device_ = std::exchange(other.logical_device_, {});
    handle_ = std::exchange(other.handle_, VK_NULL_HANDLE);

    return *this;
}

void sgf::rhi::VulkanDescriptorSetLayout::destroy()
{
    if(handle_)
    {
        vkDestroyDescriptorSetLayout(logical_device_->handle_, handle_, context_->allocator_.get());
        handle_ = VK_NULL_HANDLE;
    }
}

std::error_code sgf::rhi::VulkanDescriptorSetLayout::create(const DescriptorSetLayoutCreateInfo& create_info)
{
    const auto* vulkan_context = static_cast<const VulkanContext*>(create_info.context);
    const auto* vulkan_logical_device = static_cast<const VulkanLogicalDevice*>(create_info.logical_device);
    if(!vulkan_context || !vulkan_logical_device)
    {
        return VulkanError::kInvalidArgument;
    }

    context_ = vulkan_context;
    logical_device_ = vulkan_logical_device;

    core::Vector<VkDescriptorSetLayoutBinding> vulkan_bindings(create_info.bindings.size());
    for(size_t i = 0; i < create_info.bindings.size(); ++i)
    {
        const auto& binding = create_info.bindings[i];
        auto& vulkan_binding = vulkan_bindings[i];
        vulkan_binding.binding = binding.binding;
        vulkan_binding.stageFlags = toVkShaderStageFlags(binding.stages);
        vulkan_binding.descriptorCount = binding.descriptor_count;
        vulkan_binding.descriptorType = toVkDescriptorType(binding.type);
    }

    VkDescriptorSetLayoutCreateInfo layout_info{};
    layout_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    layout_info.bindingCount = static_cast<std::uint32_t>(vulkan_bindings.size());
    layout_info.pBindings = vulkan_bindings.data();

    if(vkCreateDescriptorSetLayout(vulkan_logical_device->handle_, &layout_info, vulkan_context->allocator_.get(), &handle_) != VK_SUCCESS)
    {
        return VulkanError::kCannotCreateDescriptorSetLayout;
    }

    return {};
}
