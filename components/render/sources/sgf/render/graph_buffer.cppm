//
// Created by stuka on 10.12.2026.
//

export module sgf.render:graph_buffer;

import std;
import sgf.rhi;
import sgf.core;
import :graph_slot;
import :resource_access;

export namespace sgf::render
{
    /// Buffer slot stored in SystemContext.
    /// A concrete buffer resource derives from this and keeps it as the first base.
    struct GraphBuffer : GraphSlot
    {
        GraphBuffer() :
            GraphSlot(core::typeIndex<GraphBuffer>())
        { }

        rhi::IBuffer* buffer {};
        std::size_t size {};
        rhi::BufferType type = rhi::BufferType::kStorage;
        bool host_coherent = false;
        /// Previous GPU access. Empty until the first use, which has no barrier.
        std::optional<ResourceAccess> access;

        [[nodiscard]] std::error_code validate() const noexcept
        {
            if(size == 0) return core::Error::kInvalidArgument;
            return {};
        }

        [[nodiscard]] bool matches(const core::UniquePtr<rhi::IBuffer>& item) const
        {
            return item
                && item->valid()
                && item->size() == size
                && item->type() == type
                && item->hostCoherent() == host_coherent;
        }

        void bind(core::UniquePtr<rhi::IBuffer>& item) noexcept
        {
            buffer = item.get();
        }

        void unbind() noexcept
        {
            buffer = {};
        }
    };
}
