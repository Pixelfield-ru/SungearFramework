//
// Created by stuka on 02.12.2026.
//

export module sgf.render:render_graph_scheduler;

import std;
import sgf.runtime;
import sgf.rhi;
import sgf.core;
import :graph_image;
import :render_graph;

export namespace sgf::render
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
