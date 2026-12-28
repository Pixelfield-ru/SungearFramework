//
// Created by stuka on 28.12.2026.
//

export module sgf.common:sgs_importer;

import std;
import sgf.assets;
import sgf.scene;

export namespace sgf::common
{
    struct SgsImporter final : assets::IAssetImporter<scene::Scene>
    {
        [[nodiscard]] std::span<const std::string_view> extensions() const override;
        [[nodiscard]] std::error_code importSource(
            const std::filesystem::path& source, scene::Scene& asset, assets::AssetServer& server) override;
    };
}
