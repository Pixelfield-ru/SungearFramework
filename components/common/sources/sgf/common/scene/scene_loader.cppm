//
// Created by stuka on 28.12.2026.
//

export module sgf.common:scene_loader;

import std;
import sgf.assets;
import sgf.core;
import sgf.scene;

export namespace sgf::common
{
    struct SceneLoader final : assets::IAssetLoader<scene::Scene>
    {
        explicit SceneLoader(allocator_type allocator = {}) :
            IAssetLoader(allocator)
        { }

        [[nodiscard]] std::error_code loadBaked(std::span<const std::byte> bytes,
                                                std::span<const assets::AnyHandle> dependencies,
                                                scene::Scene& asset) override;
        [[nodiscard]] std::expected<core::Vector<std::byte>, std::error_code> saveBaked(const scene::Scene& asset) override;

        [[nodiscard]] std::error_code loadMeta(const std::filesystem::path& source, assets::AssetId id) override;
        [[nodiscard]] std::error_code writeMeta(const std::filesystem::path& source, assets::AssetId id) override;

        [[nodiscard]] core::Vector<assets::AnyHandle> dependencies(const scene::Scene& asset) override;
    };
}
