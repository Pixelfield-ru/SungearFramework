//
// Created by stuka on 02.12.2026.
//

#pragma once

#include <expected>
#include <functional>
#include <system_error>

#include "sgf/core/log.h"
#include "sgf/core/structures/pool.h"
#include "sgf/render/graph_image.h"
#include "sgf/render/render_graph.h"

namespace sgf::render
{
    using CreateGraphImage = std::function<std::expected<core::UniquePtr<rhi::IImage>, std::error_code>(const GraphImage&)>;

    struct RenderGraphSchedulerCreateInfo final
    {
        const RenderGraph* graph {};
        runtime::SystemContext* context {};
        core::Pool<PooledImage>* images {};
        CreateGraphImage create_image {};
        const core::LogCallback* debug_output {};
    };

    /// Records one frame of a compiled render graph.
    /// Each scheduler keeps the image pool it was given, so frames in flight do not share images.
    /// runOnce walks the compiled steps on one thread. It does not insert barriers.
    struct RenderGraphScheduler final
    {
        RenderGraphScheduler() = default;
        RenderGraphScheduler(const RenderGraphScheduler&) = delete;
        RenderGraphScheduler(RenderGraphScheduler&&) = delete;

        [[nodiscard]] std::error_code runOnce();

        RenderGraphScheduler& operator=(const RenderGraphScheduler&) = delete;
        RenderGraphScheduler& operator=(RenderGraphScheduler&&) = delete;

        [[nodiscard]] static std::error_code create(RenderGraphSchedulerCreateInfo create_info, RenderGraphScheduler& output);

    private:
        RenderGraphSchedulerCreateInfo create_info_ {};
    };
}
