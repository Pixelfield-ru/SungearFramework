//
// Created by stuka on 23.12.2026.
//

module;

#include <glm/mat4x4.hpp>

export module sgf.common:convert;

import std;
import sgf.assets;
import sgf.core;
import sgf.render;
import sgf.rhi;
import sgf.scene;

export namespace sgf::common::render
{
    /// GPU buffers and textures reused across conversions.
    /// A cached mesh or image is uploaded again when its asset version,
    /// generation, or primitive changes.
    struct ConvertCache final
    {
        struct MeshKey final
        {
            std::uint64_t owner {};
            std::uint32_t mesh {};
            std::uint32_t primitive {};
            bool from_asset {};

            [[nodiscard]] friend bool operator==(MeshKey left, MeshKey right) noexcept
            {
                return left.owner == right.owner &&
                    left.mesh == right.mesh &&
                    left.primitive == right.primitive &&
                    left.from_asset == right.from_asset;
            }
        };

        struct MeshKeyHash final
        {
            [[nodiscard]] std::size_t operator()(MeshKey key) const noexcept
            {
                std::size_t hash = std::hash<std::uint64_t>{}(key.owner);
                hash ^= std::hash<std::uint32_t>{}(key.mesh) + 0x9e3779b9u + (hash << 6) + (hash >> 2);
                hash ^= std::hash<std::uint32_t>{}(key.primitive) + 0x9e3779b9u + (hash << 6) + (hash >> 2);
                hash ^= std::hash<bool>{}(key.from_asset) + 0x9e3779b9u + (hash << 6) + (hash >> 2);
                return hash;
            }
        };

        struct MeshGpu final
        {
            core::UniquePtr<rhi::IBuffer> vertices;
            core::UniquePtr<rhi::IBuffer> indices;
            std::uint32_t index_count {};
            std::uint32_t version {};
            std::uint32_t generation {};
            std::uint64_t primitive_hash {};
        };

        struct ImageGpu final
        {
            core::UniquePtr<rhi::IImage> image;
            const rhi::IImageView* view {};
            std::uint32_t version {};
            std::uint32_t generation {};
            std::uint32_t width {};
            std::uint32_t height {};
            std::uint32_t channels {};
        };

        ConvertCache() = default;
        ConvertCache(const ConvertCache&) = delete;
        ConvertCache(ConvertCache&&) noexcept = default;
        ConvertCache& operator=(const ConvertCache&) = delete;
        ConvertCache& operator=(ConvertCache&&) noexcept = default;

        void clear() noexcept;

        const rhi::IContext* context {};
        rhi::ILogicalDevice* device {};
        core::UniquePtr<rhi::ISampler> sampler;
        ImageGpu white;
        core::UnorderedMap<assets::AssetId, ImageGpu> images;
        core::UnorderedMap<MeshKey, MeshGpu, MeshKeyHash> meshes;
    };

    using ConvertSource = std::variant<
        const scene::Scene*,
        assets::Handle<assets::Model>,
        const assets::Model*>;

    /// Inputs of one conversion. cache may be null: result then owns the GPU objects.
    struct ConvertInfo final
    {
        const rhi::IContext* context {};
        rhi::ILogicalDevice* device {};
        ConvertCache* cache {};
        ConvertSource source;
        glm::mat4 root { 1.0f };
    };

    /// render scene produced by convert. GPU pointers stay valid while cache lives.
    struct ConvertResult final
    {
        sgf::render::Scene scene;
        ConvertCache cache;
    };

    /// Builds a render scene from an ECS scene, a model handle, or a model.
    /// Creates or reuses vertex buffers, index buffers and textures.
    [[nodiscard]] std::expected<ConvertResult, std::error_code> convert(const ConvertInfo& info);
}
