//
// Created by stuka on 29.11.2026.
//

#pragma once

#include <cstddef>
#include <cstdint>
#include <utility>

namespace sgf::shading
{
    // Common texture slots. Append new values before kCount so existing indices stay put.
    enum class TextureType : std::uint8_t
    {
        kBaseColor = 0,
        kMetallicRoughness = 1,
        kNormal = 2,
        kOcclusion = 3,
        kEmissive = 4,
        kCount = 5
    };

    inline constexpr std::size_t texture_slot_count = static_cast<std::size_t>(TextureType::kCount);
}
