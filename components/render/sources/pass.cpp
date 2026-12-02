//
// Created by stuka on 02.12.2026.
//

#include "sgf/render/pass.h"

#include <algorithm>
#include <ranges>

namespace
{
    void appendType(sgf::core::Vector<std::uint32_t>& types, std::uint32_t type)
    {
        if(std::ranges::contains(types, type)) return;

        types.push_back(type);
    }
}

std::span<const std::uint32_t> sgf::render::IPass::reads() const noexcept
{
    cacheAccess();
    return reads_;
}

std::span<const std::uint32_t> sgf::render::IPass::writes() const noexcept
{
    cacheAccess();
    return writes_;
}

std::error_code sgf::render::IPass::initialize(runtime::SystemContext&)
{
    return {};
}

void sgf::render::IPass::cacheAccess() const
{
    if(access_ready_) return;

    reads_.clear();
    writes_.clear();

    for(const auto& use : uses())
    {
        if(isWrite(use.access)) appendType(writes_, use.type);
        else appendType(reads_, use.type);
    }

    for(const auto type : extraReads()) appendType(reads_, type);
    for(const auto type : extraWrites()) appendType(writes_, type);

    access_ready_ = true;
}
