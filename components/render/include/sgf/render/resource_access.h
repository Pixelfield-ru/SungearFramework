//
// Created by stuka on 02.12.2026.
//

#pragma once

#include <cstdint>

namespace sgf::render
{
    enum class ResourceAccess : std::uint8_t
    {
        kColorWrite,
        kDepthWrite,
        kShaderRead,
        kTransferSrc,
        kTransferDst
    };

    struct ResourceUse
    {
        /// Type of resource.
        std::uint32_t type {};
        ResourceAccess access = ResourceAccess::kShaderRead;
    };

    [[nodiscard]] constexpr bool isWrite(ResourceAccess access) noexcept
    {
        return access == ResourceAccess::kColorWrite
            || access == ResourceAccess::kDepthWrite
            || access == ResourceAccess::kTransferDst;
    }
}
