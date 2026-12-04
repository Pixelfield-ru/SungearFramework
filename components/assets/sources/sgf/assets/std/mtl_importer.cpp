//
// Created by stuka on 16.11.2026.
//

module sgf.assets;

import std;
import sgf.core;

std::span<const std::string_view> sgf::assets::MtlImporter::extensions() const
{
    static constexpr std::array<std::string_view, 1> ext { ".mtl" };
    return ext;
}

std::error_code sgf::assets::MtlImporter::importSource(const std::filesystem::path&, Material&, AssetServer&)
{
    // todo: import mtl files
    return {};
}
