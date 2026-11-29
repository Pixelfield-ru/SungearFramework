//
// Created by stuka on 29.11.2026.
//

#pragma once

#include <cstdint>

namespace sgf::shading
{
    enum class AlphaMode : std::uint8_t
    {
        kOpaque,
        kMask,
        kBlend
    };
}
