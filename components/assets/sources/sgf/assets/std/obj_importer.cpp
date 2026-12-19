//
// Created by stuka on 18.11.2026.
//

module sgf.assets;

import std;
import sgf.core;

std::span<const std::string_view> sgf::assets::ObjImporter::extensions() const
{
    static constexpr std::array<std::string_view, 1> ext { ".obj" };
    return ext;
}

std::error_code sgf::assets::ObjImporter::importSource(const std::filesystem::path&, Model&, AssetServer&)
{
    // todo: impl
    return {};
}
