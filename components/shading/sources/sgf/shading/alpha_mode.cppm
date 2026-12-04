//
// Created by stuka on 29.11.2026.
//

export module sgf.shading:alpha_mode;

import std;

export namespace sgf::shading
{
    enum class AlphaMode : std::uint8_t
    {
        kOpaque,
        kMask,
        kBlend
    };
}
