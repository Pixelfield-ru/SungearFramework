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

    /// Graph of pass dependencies.
    /// Determines the order of the passages and the placement of barriers.
    struct RenderGraph final
    {
        using allocator_type = std::pmr::polymorphic_allocator<>;

        struct Step final
        {
            using allocator_type = std::pmr::polymorphic_allocator<>;

            IPass* pass {};
            /// Resources types this step is the first to use.
            core::Vector<std::uint32_t> acquires;
            /// Resources types whose last use is this step.
            core::Vector<std::uint32_t> releases;

            Step(const allocator_type& alloc = {}) noexcept :
                acquires(alloc),
                releases(alloc)
            { }
            Step(const Step&) = default;
            Step(const Step& other, const allocator_type& alloc) :
                pass(other.pass),
                acquires(other.acquires, alloc),
                releases(other.releases, alloc)
            { }
            Step(Step&&) = default;
            Step(Step&& other, const allocator_type& alloc) :
                pass(other.pass),
                acquires(std::move(other.acquires), alloc),
                releases(std::move(other.releases), alloc)
            { }

            [[nodiscard]] allocator_type get_allocator() const noexcept
            {
                return acquires.get_allocator();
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

        /// Changes on every build.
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
         * Each pass initialize() emplaces its resources, then the system graph,
         * the linear record order (steps), and the resource lifetimes are built.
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
