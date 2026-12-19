//
// Created by stuka on 25.10.2026.
//

export module sgf.assets:state;

import std;

export namespace sgf::assets
{
    enum class AssetState : std::uint8_t
    {
        kUnloaded,
        kLoaded,
        kLoading,
        kFailed
    };
}
