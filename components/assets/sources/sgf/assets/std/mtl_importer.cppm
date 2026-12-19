//
// Created by stuka on 16.11.2026.
//

export module sgf.assets:std.mtl_importer;

import std;
import :std.material;
import :importer;

export namespace sgf::assets
{
    struct MtlImporter final : IAssetImporter<Material>
    {
        [[nodiscard]] std::span<const std::string_view> extensions() const override;
        [[nodiscard]] std::error_code importSource(const std::filesystem::path& source, Material& asset, AssetServer& server) override;
    };
}
