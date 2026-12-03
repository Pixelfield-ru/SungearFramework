//
// Created by stuka on 02.12.2026.
//

#include "sgf/render/render_graph.h"

#include <ranges>

#include "sgf/core/errors.h"

namespace
{
    struct Lifetime
    {
        std::uint32_t first {};
        std::uint32_t last {};
    };
}

std::error_code sgf::render::RenderGraph::build(const RenderGraphBuildInfo& build_info, RenderGraph& output)
{
    output.compiled_ = false;
    output.steps_.clear();
    output.passes_.assign(build_info.passes.begin(), build_info.passes.end());
    ++output.generation_;

    if(!build_info.context) return core::Error::kInvalidArgument;
    if(!build_info.debug_output) return core::Error::kInvalidArgument;

    // check passes
    for(const auto* pass : output.passes_)
    {
        if(!pass) return core::Error::kInvalidArgument;
    }

    // passes emplace the resources in the context the system graph is about to require
    for(auto* pass : output.passes_)
    {
        if(const auto error = pass->initialize(*build_info.context)) return error;
    }

    // collect all systems
    core::Vector<runtime::ISystem*> systems(output.passes_.size(), output.get_allocator());
    for(std::size_t i = 0; i < output.passes_.size(); ++i)
    {
        systems[i] = output.passes_[i];
    }

    runtime::SystemGraphBuildInfo info;
    info.systems = systems;
    info.context = build_info.context;
    info.debug_output = build_info.debug_output;

    // build graph
    if(const auto error = runtime::SystemGraph::build(info, output.graph_)) return error;

    // collect remaining dependencies for all nodes
    core::Vector<std::uint32_t> remaining(output.graph_.nodes.size(), output.get_allocator());
    for(const auto& node : output.graph_.nodes)
    {
        remaining[node.index] = node.dependency_count;
    }

    // current list of ready nodes.
    // entries are always ready (they don't have previous steps)
    core::Deque<std::uint32_t> ready(output.get_allocator());
    for(const auto entry : output.graph_.entries)
    {
        ready.push_back(entry);
    }

    // sequence of graph nodes execution
    core::Vector<std::uint32_t> order(output.get_allocator());
    order.reserve(output.graph_.nodes.size());

    // collect nodes step by step
    while(!ready.empty())
    {
        const auto index = ready.front();
        ready.pop_front();
        order.push_back(index);

        for(const auto successor : output.graph_.nodes[index].successors)
        {
            auto& left = remaining[successor];
            --left;
            if(left > 0) continue;

            ready.push_back(successor);
        }
    }

    // if order and nodes has different size then it is unexpected error (all nodes must be executed)
    if(order.size() != output.graph_.nodes.size()) return core::Error::kUnexpectedError;

    // creating steps
    for(const auto index : order)
    {
        Step step(output.get_allocator());
        step.pass = static_cast<IPass*>(output.graph_.nodes[index].system);
        output.steps_.push_back(std::move(step));
    }

    core::UnorderedMap<std::uint32_t, Lifetime> lifetimes(output.get_allocator());
    for(std::uint32_t step_index = 0; step_index < output.steps_.size(); ++step_index)
    {
        // check resources use for every step
        for(const auto& use : output.steps_[step_index].pass->uses())
        {
            // trying to emplace lifetime for this type of resource.
            // first step is the current step (if lifetime was not defined earlier)
            const auto [it, inserted] = lifetimes.try_emplace(use.type, Lifetime { step_index, step_index });
            if(inserted)
            {
                // if current step is first step that acquires current resource (use) then
                // push resource type to list of acquirable resources
                output.steps_[step_index].acquires.push_back(use.type);
                continue;
            }

            // move end of lifetime to the current step (current step is last step that uses current resource)
            it->second.last = step_index;
        }
    }

    // insert releasable resources for every step
    for(const auto& [type, life] : lifetimes)
    {
        output.steps_[life.last].releases.push_back(type);
    }

    output.compiled_ = true;
    return {};
}
