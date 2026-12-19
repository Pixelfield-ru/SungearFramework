//
// Created by stuka on 30.11.2026.
//

export module sgf.rhi:descriptor_set_layout;

import std;
import sgf.core;
import :types;

export namespace sgf::rhi
{
    struct IContext;
    struct ILogicalDevice;

    struct DescriptorSetLayoutBinding final
    {
        std::uint32_t binding {};
        DescriptorType type = DescriptorType::kStorageBuffer;
        std::uint32_t descriptor_count {};
        ShaderStageType stages = ShaderStageType::kUnknown;
    };

    struct DescriptorSetLayoutCreateInfo final
    {
        using allocator_type = std::pmr::polymorphic_allocator<>;

        const IContext* context {};
        ILogicalDevice* logical_device {};
        core::Vector<DescriptorSetLayoutBinding> bindings;

        DescriptorSetLayoutCreateInfo(const allocator_type& alloc = {}) :
            bindings(alloc)
        { }
        DescriptorSetLayoutCreateInfo(const DescriptorSetLayoutCreateInfo&) = default;
        DescriptorSetLayoutCreateInfo(const DescriptorSetLayoutCreateInfo& other, const allocator_type& alloc) :
            context(other.context),
            logical_device(other.logical_device),
            bindings(other.bindings, alloc)
        { }
        DescriptorSetLayoutCreateInfo(DescriptorSetLayoutCreateInfo&&) = default;
        DescriptorSetLayoutCreateInfo(DescriptorSetLayoutCreateInfo&& other, const allocator_type& alloc) :
            context(other.context),
            logical_device(other.logical_device),
            bindings(std::move(other.bindings), alloc)
        { }

        [[nodiscard]] allocator_type get_allocator() const noexcept
        {
            return bindings.get_allocator();
        }

        DescriptorSetLayoutCreateInfo& operator=(const DescriptorSetLayoutCreateInfo&) = default;
        DescriptorSetLayoutCreateInfo& operator=(DescriptorSetLayoutCreateInfo&&) = default;
    };

    struct IDescriptorSetLayout
    {
        virtual ~IDescriptorSetLayout() = default;

    private:
        virtual void destroy() = 0;
        [[nodiscard]] virtual std::error_code create(const DescriptorSetLayoutCreateInfo& create_info) = 0;
    };
}
