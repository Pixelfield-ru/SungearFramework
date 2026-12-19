//
// Created by stuka on 18.11.2026.
//

export module sgf.assets:std.gltf_importer;

import std;
import :std.model;
import :importer;

export namespace sgf::assets
{
    struct GltfImporter final : IAssetImporter<Model>
    {
        [[nodiscard]] std::span<const std::string_view> extensions() const override;
        [[nodiscard]] std::error_code importSource(const std::filesystem::path& source, Model& asset, AssetServer& server) override;
    };
}
