//
// Created by stuka on 16.12.2026.
//

export module sgf.render:render_pipeline;

import std;
import sgf.runtime;
import sgf.rhi;
import sgf.core;
import :pass;
import :proxy;
import :render_graph;
import :render_graph_scheduler;

export namespace sgf::render
{
    /// Per-frame inputs written into the pipeline context before the graph runs.
    /// A camera and a swapchain image, when this pipeline has them, are its own slots.
    struct Frame final
    {
        /// Already begun. The scheduler records barriers and passes into it.
        rhi::ICommandBuffer* commands {};
        /// Scene cache for this run. Null when the frame draws no scene.
        /// The caller syncs it before run. Passes read material sets from it.
        Proxy* proxy {};
    };

    /// Owns the passes, the compiled graph, and the context those passes fill.
    /// A derived pipeline creates the passes and emplaces its own context slots.
    struct IPipeline
    {
        using allocator_type = std::pmr::polymorphic_allocator<>;

        explicit IPipeline(const allocator_type& alloc = {});
        virtual ~IPipeline() = default;

        /// Creates the derived passes and compiles the graph into this context.
        [[nodiscard]] std::error_code build(const core::LogCallback* debug_output);

        /// Writes the frame and runs the graph once.
        /// The caller syncs the scene proxy before this when the scene changed.
        [[nodiscard]] std::error_code run(const Frame& frame);

        [[nodiscard]] RenderGraph& graph() noexcept
        {
            return graph_;
        }

        [[nodiscard]] const RenderGraph& graph() const noexcept
        {
            return graph_;
        }

        [[nodiscard]] runtime::SystemContext& context() noexcept
        {
            return context_;
        }

        [[nodiscard]] const runtime::SystemContext& context() const noexcept
        {
            return context_;
        }

        /// Pools are registered here after build.
        [[nodiscard]] RenderGraphScheduler& scheduler() noexcept
        {
            return scheduler_;
        }

        [[nodiscard]] allocator_type get_allocator() const noexcept
        {
            return passes_.get_allocator();
        }

        IPipeline(const IPipeline&) = delete;
        IPipeline(IPipeline&&) = delete;
        IPipeline& operator=(const IPipeline&) = delete;
        IPipeline& operator=(IPipeline&&) = delete;

    protected:
        const core::LogCallback* debug_output_ {};

        /// Emplaces slots this pipeline owns. Called from build before the passes initialize.
        /// A camera or a swapchain image, when this pipeline has one, is stored here rather than in Frame.
        [[nodiscard]] virtual std::error_code prepareContext(runtime::SystemContext& context)
        {
            return {};
        }

        /// Fills passes owned by this pipeline. Called from build after prepareContext.
        [[nodiscard]] virtual std::error_code createPasses(core::Vector<core::UniquePtr<IPass>>& passes) = 0;

    private:
        core::Vector<core::UniquePtr<IPass>> passes_;
        RenderGraph graph_;
        runtime::SystemContext context_;
        RenderGraphScheduler scheduler_;
    };
}
