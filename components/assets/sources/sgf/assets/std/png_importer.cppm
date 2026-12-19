//
// Created by stuka on 16.11.2026.
//

export module sgf.assets:std.png_importer;

import std;
import :std.image;
import :importer;

export namespace sgf::assets
{
    struct PngImporter final : IAssetImporter<Image>
    {
        [[nodiscard]] std::span<const std::string_view> extensions() const override;
        [[nodiscard]] std::error_code importSource(const std::filesystem::path& source, Image& asset, AssetServer& server) override;
    };
}
