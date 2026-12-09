//
// Created by stuka on 28.11.2026.
//

export module sgf.render:pass;

import std;
import sgf.runtime;
import sgf.core;
import :resource_access;

export namespace sgf::render
{
    struct IPass : runtime::ISystem
    {
        [[nodiscard]] virtual std::span<const ResourceUse> uses() const noexcept = 0;

        /// Types that order the pass and are not graph (GPU) resources.
        [[nodiscard]] virtual std::span<const std::uint32_t> extraReads() const noexcept
        {
            return {};
        }

        /// Types that order the pass and are not graph (GPU) resources.
        [[nodiscard]] virtual std::span<const std::uint32_t> extraWrites() const noexcept
        {
            return {};
        }

        /// Types of GPU resources to put barriers and change layouts.
        [[nodiscard]] std::span<const std::uint32_t> reads() const noexcept final;
        /// Types of GPU resources to put barriers and change layouts.
        [[nodiscard]] std::span<const std::uint32_t> writes() const noexcept final;

    protected:
        void invalidateAccess() const noexcept;

    private:
        void cacheAccess() const;

        mutable core::Vector<std::uint32_t> reads_;
        mutable core::Vector<std::uint32_t> writes_;
        mutable bool access_ready_ = false;
    };
}
