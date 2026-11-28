//
// Created by stuka on 29.11.2026.
//

#pragma once

#include <cstdint>
#include <cstddef>
#include <glm/mat4x4.hpp>

#include "sgf/core/memory.h"
#include "sgf/rhi/types.h"

// todo: refactor

namespace sgf::rhi
{
    struct IImageView;
    struct ISampler;
    struct IBuffer;
}

namespace sgf::render
{
    inline constexpr std::uint32_t kInvalidIndex = ~std::uint32_t{0};

    inline constexpr std::uint32_t kBaseColor = 0;
    inline constexpr std::uint32_t kMetallic = 1;
    inline constexpr std::uint32_t kRoughness = 2;
    inline constexpr std::uint32_t kAlphaCutoff = 3;
    inline constexpr std::uint32_t kBaseColorTexture = 4;

    struct Item final
    {
        const rhi::IBuffer* vertices {};
        const rhi::IBuffer* indices {};
        std::uint32_t index_count {};
        rhi::IndexType index_type = rhi::IndexType::kUint32;

        glm::mat4 world = glm::mat4(1.0f);
        const rhi::IBuffer* instances_data {};
        std::uint32_t instance_count = 1;

        std::uint32_t material = kInvalidIndex;
    };

    // todo: put in a separate component because i have the same sgf::assets::Material::AlphaMode
    enum class AlphaMode : std::uint8_t
    {
        kOpaque,
        kMask,
        kBlend
    };

    struct MaterialParam final
    {
        std::uint32_t id {};
        std::uint32_t offset {};
        std::uint32_t size {};
    };

    struct MaterialTexture final
    {
        std::uint32_t id {};
        const rhi::IImageView* view {};
        const rhi::ISampler* sampler {};
    };

    struct Material final
    {
        using allocator_type = std::pmr::polymorphic_allocator<>;

        std::uint32_t version {};
        core::Vector<std::byte> parameters;
        core::Vector<MaterialParam> params;
        core::Vector<MaterialTexture> textures;
        AlphaMode alpha = AlphaMode::kOpaque;
        bool double_sided = false;

        explicit Material(const allocator_type& alloc = {}) :
            parameters(alloc),
            params(alloc),
            textures(alloc)
        { }
        Material(const Material&) = default;
        Material(const Material& other, const allocator_type& alloc) :
            version(other.version),
            parameters(other.parameters, alloc),
            params(other.params, alloc),
            textures(other.textures, alloc),
            alpha(other.alpha),
            double_sided(other.double_sided)
        { }
        Material(Material&&) = default;
        Material(Material&& other, const allocator_type& alloc) noexcept :
            version(other.version),
            parameters(std::move(other.parameters), alloc),
            params(std::move(other.params), alloc),
            textures(std::move(other.textures), alloc),
            alpha(other.alpha),
            double_sided(other.double_sided)
        { }

        [[nodiscard]] allocator_type get_allocator() const noexcept
        {
            return parameters.get_allocator();
        }

        Material& operator=(const Material&) = default;
        Material& operator=(Material&&) noexcept = default;
    };

    struct Scene final
    {
        using allocator_type = std::pmr::polymorphic_allocator<>;

        core::Vector<Material> materials;
        core::Vector<Item> items;

        explicit Scene(const allocator_type& alloc = {}) :
            materials(alloc),
            items(alloc)
        { }
        Scene(const Scene&) = default;
        Scene(const Scene& other, const allocator_type& alloc) :
            materials(other.materials, alloc),
            items(other.items, alloc)
        { }
        Scene(Scene&&) noexcept = default;
        Scene(Scene&& other, const allocator_type& alloc) noexcept :
            materials(std::move(other.materials), alloc),
            items(std::move(other.items), alloc)
        { }

        [[nodiscard]] allocator_type get_allocator() const noexcept
        {
            return materials.get_allocator();
        }

        Scene& operator=(const Scene&) = default;
        Scene& operator=(Scene&&) noexcept = default;
    };
}
