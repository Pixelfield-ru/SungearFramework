//
// Created by stuka on 02.12.2026.
//

export module sgf.render:resource_access;

import std;
import sgf.rhi;

export namespace sgf::render
{
    enum class ResourceAccess : std::uint8_t
    {
        kColorWrite,
        kDepthWrite,
        kShaderRead,
        kTransferSrc,
        kTransferDst
    };

    struct ResourceUse final
    {
        /// Type of resource.
        std::uint32_t type {};
        ResourceAccess access = ResourceAccess::kShaderRead;
    };

    [[nodiscard]] constexpr rhi::ImageLayout imageLayout(ResourceAccess access) noexcept
    {
        switch(access)
        {
            case ResourceAccess::kColorWrite: return rhi::ImageLayout::kColorAttachment;
            case ResourceAccess::kDepthWrite: return rhi::ImageLayout::kDepthAttachment;
            case ResourceAccess::kShaderRead: return rhi::ImageLayout::kShaderReadOnly;
            case ResourceAccess::kTransferSrc: return rhi::ImageLayout::kTransferSrc;
            case ResourceAccess::kTransferDst: return rhi::ImageLayout::kTransferDst;
        }

        return rhi::ImageLayout::kUndefined;
    }

    /// Shader read after shader read does not need a barrier. Any write or transfer does.
    [[nodiscard]] constexpr bool needsBarrier(ResourceAccess previous, ResourceAccess next) noexcept
    {
        return previous != ResourceAccess::kShaderRead || next != ResourceAccess::kShaderRead;
    }

    [[nodiscard]] constexpr rhi::BufferAccess bufferAccess(ResourceAccess access, rhi::BufferType type) noexcept
    {
        switch(access)
        {
            case ResourceAccess::kTransferSrc: return rhi::BufferAccess::kTransferRead;
            case ResourceAccess::kTransferDst: return rhi::BufferAccess::kTransferWrite;
            case ResourceAccess::kColorWrite:
            case ResourceAccess::kDepthWrite:
                return rhi::BufferAccess::kStorageWrite;
            case ResourceAccess::kShaderRead:
                break;
        }

        if((type & rhi::BufferType::kVertex) != rhi::BufferType {}) return rhi::BufferAccess::kVertexRead;
        if((type & rhi::BufferType::kIndex) != rhi::BufferType {}) return rhi::BufferAccess::kIndexRead;
        if((type & rhi::BufferType::kIndirect) != rhi::BufferType {}) return rhi::BufferAccess::kIndirectRead;
        if((type & rhi::BufferType::kUniform) != rhi::BufferType {}) return rhi::BufferAccess::kUniformRead;
        if((type & rhi::BufferType::kTransferSrc) != rhi::BufferType {}) return rhi::BufferAccess::kTransferRead;
        if((type & rhi::BufferType::kTransferDst) != rhi::BufferType {}) return rhi::BufferAccess::kTransferWrite;
        return rhi::BufferAccess::kStorageRead;
    }

    [[nodiscard]] constexpr bool isWrite(ResourceAccess access) noexcept
    {
        return access == ResourceAccess::kColorWrite
            || access == ResourceAccess::kDepthWrite
            || access == ResourceAccess::kTransferDst;
    }
}
