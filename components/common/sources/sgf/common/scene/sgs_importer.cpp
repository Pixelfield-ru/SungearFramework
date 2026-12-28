//
// Created by stuka on 28.12.2026.
//

module sgf.common;

import std;
import sgf.assets;
import sgf.core;
import sgf.scene;
import sgf.serialization;

std::span<const std::string_view> sgf::common::SgsImporter::extensions() const
{
    static constexpr std::array<std::string_view, 1> ext { ".sgs" };
    return ext;
}

std::error_code sgf::common::SgsImporter::importSource(
    const std::filesystem::path& source, scene::Scene& asset, assets::AssetServer&)
{
    auto file = core::readFile(source, asset.get_allocator());
    if(!file) return file.error();

    serialization::JsonReader reader { asset.get_allocator() };
    const std::string_view text {
        reinterpret_cast<const char*>(file->data()),
        file->size()
    };
    if(const auto err = reader.parse(text)) return err;

    serialization::Serializer serializer { nullptr, &reader, asset.get_allocator() };
    return serializer.deserialize(asset);
}
