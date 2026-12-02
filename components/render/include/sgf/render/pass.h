//
// Created by stuka on 28.11.2026.
//

#pragma once

#include <span>

#include "sgf/render/resource_access.h"
#include "sgf/runtime/system/system.h"

namespace sgf::render
{
    struct IPass : runtime::ISystem
    {
        [[nodiscard]] virtual std::span<const ResourceUse> uses() const noexcept = 0;

        // todo: maybe remove??
        /// Types that order the pass and are not graph images. Recording and the camera go here.
        [[nodiscard]] virtual std::span<const std::uint32_t> extraReads() const noexcept
        {
            return {};
        }

        [[nodiscard]] virtual std::span<const std::uint32_t> extraWrites() const noexcept
        {
            return {};
        }

        [[nodiscard]] std::span<const std::uint32_t> reads() const noexcept override;
        [[nodiscard]] std::span<const std::uint32_t> writes() const noexcept override;

        [[nodiscard]] std::error_code initialize(runtime::SystemContext& context) override;

    protected:
        void invalidateAccess() const noexcept
        {
            access_ready_ = false;
        }

    private:
        void cacheAccess() const;

        mutable core::Vector<std::uint32_t> reads_;
        mutable core::Vector<std::uint32_t> writes_;
        mutable bool access_ready_ = false;
    };
}
