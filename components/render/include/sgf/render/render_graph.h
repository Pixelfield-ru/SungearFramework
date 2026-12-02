//
// Created by stuka on 02.12.2026.
//

#pragma once

#include <span>
#include <system_error>

#include "sgf/core/log.h"
#include "sgf/core/memory.h"
#include "sgf/render/pass.h"
#include "sgf/runtime/system/system_graph.h"

namespace sgf::render
{
    struct RenderGraph;

    struct RenderGraphBuildInfo final
    {
        std::span<IPass* const> passes;
        runtime::SystemContext* context {};
        const core::LogCallback* debug_output {};
    };

    /// Passes of one way of rendering, and the order and image lifetimes compiled from them.
    /// Recording a frame is RenderGraphScheduler::runOnce. Barriers are not inserted here.
    struct RenderGraph final
    {
        using allocator_type = std::pmr::polymorphic_allocator<>;

        struct Step final
        {
            using allocator_type = std::pmr::polymorphic_allocator<>;

            IPass* pass {};
            /// Image types this step is the first to use.
            core::Vector<std::uint32_t> acquire;
            /// Image types whose last use is this step.
            core::Vector<std::uint32_t> release_after;

            Step(const allocator_type& alloc = {}) noexcept :
                acquire(alloc),
                release_after(alloc)
            { }
            Step(const Step&) = default;
            Step(const Step& other, const allocator_type& alloc) :
                pass(other.pass),
                acquire(other.acquire, alloc),
                release_after(other.release_after, alloc)
            { }
            Step(Step&&) = default;
            Step(Step&& other, const allocator_type& alloc) :
                pass(other.pass),
                acquire(std::move(other.acquire), alloc),
                release_after(std::move(other.release_after), alloc)
            { }

            [[nodiscard]] allocator_type get_allocator() const noexcept
            {
                return acquire.get_allocator();
            }

            Step& operator=(const Step&) = default;
            Step& operator=(Step&&) = default;
        };

        RenderGraph(const allocator_type& alloc = {}) :
            passes_(alloc),
            graph_(alloc),
            steps_(alloc)
        { }
        RenderGraph(const RenderGraph&) = delete;
        RenderGraph(RenderGraph&&) = default;
        RenderGraph(RenderGraph&& other, const allocator_type& alloc) :
            passes_(std::move(other.passes_), alloc),
            graph_(std::move(other.graph_), alloc),
            steps_(std::move(other.steps_), alloc),
            generation_(other.generation_),
            compiled_(other.compiled_)
        { }

        [[nodiscard]] std::span<IPass* const> passes() const noexcept
        {
            return passes_;
        }

        /// Changes on every build. A proxy compares this in sync.
        [[nodiscard]] std::uint32_t generation() const noexcept
        {
            return generation_;
        }

        [[nodiscard]] std::span<const Step> steps() const noexcept
        {
            return steps_;
        }

        [[nodiscard]] bool compiled() const noexcept
        {
            return compiled_;
        }

        [[nodiscard]] allocator_type get_allocator() const noexcept
        {
            return passes_.get_allocator();
        }

        /**
         * Builds the system graph, the linear record order, and image lifetimes.
         * Calls initialize on each pass after the graph is compiled.
         * Image slots must already be emplaced in the context.
         */
        [[nodiscard]] static std::error_code build(const RenderGraphBuildInfo& build_info, RenderGraph& output);

        RenderGraph& operator=(const RenderGraph&) = delete;
        RenderGraph& operator=(RenderGraph&&) = delete;

    private:
        core::Vector<IPass*> passes_;
        runtime::SystemGraph graph_;
        core::Vector<Step> steps_;
        std::uint32_t generation_ = 0;
        bool compiled_ = false;
    };
}
