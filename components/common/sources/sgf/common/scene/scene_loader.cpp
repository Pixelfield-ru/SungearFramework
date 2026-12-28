//
// Created by stuka on 28.12.2026.
//

module sgf.common;

import std;
import sgf.assets;
import sgf.core;
import sgf.scene;
import sgf.serialization;

std::error_code sgf::common::SceneLoader::loadBaked(std::span<const std::byte> bytes,
                                                    std::span<const assets::AnyHandle>,
                                                    scene::Scene& asset)
{
    serialization::JsonReader reader { asset.get_allocator() };
    const std::string_view text {
        reinterpret_cast<const char*>(bytes.data()),
        bytes.size()
    };
    if(const auto err = reader.parse(text)) return err;

    serialization::Serializer serializer { nullptr, &reader, asset.get_allocator() };
    return serializer.deserialize(asset);
}

std::expected<sgf::core::Vector<std::byte>, std::error_code> sgf::common::SceneLoader::saveBaked(
    const scene::Scene& asset)
{
    serialization::JsonWriter writer { asset.get_allocator() };
    serialization::Serializer serializer { &writer, nullptr, asset.get_allocator() };
    if(const auto err = serializer.serialize(asset)) return std::unexpected(err);

    const auto text = writer.data();
    core::Vector<std::byte> bytes { asset.get_allocator() };
    bytes.resize(text.size());
    if(!text.empty())
    {
        std::memcpy(bytes.data(), text.data(), text.size());
    }

    return bytes;
}

std::error_code sgf::common::SceneLoader::loadMeta(const std::filesystem::path&, assets::AssetId)
{
    return {};
}

std::error_code sgf::common::SceneLoader::writeMeta(const std::filesystem::path&, assets::AssetId)
{
    return {};
}

sgf::core::Vector<sgf::assets::AnyHandle> sgf::common::SceneLoader::dependencies(const scene::Scene&)
{
    return {};
}
