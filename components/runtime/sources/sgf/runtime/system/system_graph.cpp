//
// Created by stuka on 14.10.2026.
//

module sgf.runtime;

import std;
import sgf.core;
import :system.system;
import :errors;

std::error_code sgf::runtime::SystemGraph::build(
    const SystemGraphBuildInfo& build_info,
    SystemGraph& output)
{
    if(!build_info.context) return core::Error::kInvalidArgument;
    if(!build_info.debug_output) return core::Error::kInvalidArgument;

    auto* logger = build_info.debug_output;

    output.nodes.clear();
    output.entries.clear();

    output.nodes.resize(build_info.systems.size());

    const auto& context = build_info.context;

    const auto validate_access = [&](ISystem& system,
                                     std::span<const std::uint32_t> types,
                                     std::string_view access) {
        for(const auto type : types)
        {
            if(context->resources.hasType(type)) continue;
            core::LogCallback::error(logger, "System '{}' {} missing type {}.",
                                     typeid(system).name(), access, type);
            return false;
        }
        return true;
    };

    // adding nodes
    for(size_t i = 0; i < build_info.systems.size(); ++i)
    {
        auto* system = build_info.systems[i];

        // validation
        const auto system_reads = system->reads();
        if(!validate_access(*system, system_reads, "reads"))
        {
            return Error::kIncompleteSystemContext;
        }

        const auto system_writes = system->writes();
        if(!validate_access(*system, system_writes, "writes"))
        {
            return Error::kIncompleteSystemContext;
        }

        Node node(output.get_allocator());
        node.system = system;
        node.index = i;

        output.nodes[i] = std::move(node);
    }

    core::UnorderedSet<std::uint32_t> successors_set;

    // building dependencies
    for(auto& node : output.nodes)
    {
        const auto system_writes = node.system->writes();

        for(const auto write_id : system_writes)
        {
            for(auto& other : output.nodes)
            {
                if(other.index == node.index) continue;

                const auto other_sys_reads = other.system->reads();
                const auto other_sys_writes = other.system->writes();

                const auto reads_without_write = [](std::span<const std::uint32_t> reads,
                                                    std::span<const std::uint32_t> writes,
                                                    std::uint32_t type) {
                    return std::ranges::contains(reads, type) &&
                        !std::ranges::contains(writes, type);
                };

                const auto has_product_dependency = [&](ISystem& writer, ISystem& reader) {
                    for(const auto product : writer.writes())
                    {
                        if(reads_without_write(reader.reads(), reader.writes(), product))
                        {
                            return true;
                        }
                    }
                    return false;
                };

                const bool other_reads =
                    std::ranges::contains(other_sys_reads, write_id);
                const bool other_writes =
                    std::ranges::contains(other_sys_writes, write_id);

                const bool writer_to_reader =
                    other_reads && !other_writes;
                // Shared writes are ordered by insertion, unless a produced type
                // already requires the opposite order.
                const bool writer_to_writer =
                    other_writes &&
                    node.index < other.index &&
                    !has_product_dependency(*node.system, *other.system) &&
                    !has_product_dependency(*other.system, *node.system);

                // no edge (nodes dont depend on each other)
                if (!writer_to_reader && !writer_to_writer)
                    continue;

                // if current node has this successor then skipping the successor
                if(!successors_set.insert(other.index).second)
                    continue;

                ++other.dependency_count;
                node.successors.push_back(other.index);
            }
        }

        successors_set.clear();
    }

    // getting entries
    for(size_t i = 0; i < output.nodes.size(); ++i)
    {
        const auto& node = output.nodes[i];
        if(node.dependency_count > 0) continue;

        output.entries.push_back(node.index);
    }

    // initializing state to check cycles
    SystemGraphState state;
    state.remaining = core::Vector<std::uint32_t>(output.nodes.size());
    for(const auto& node : output.nodes)
    {
        state.remaining[node.index] = node.dependency_count;
    }

    // check for cycles
    auto executable_systems = output.entries;
    while(!executable_systems.empty())
    {
        const auto& node = output.nodes[executable_systems.back()];
        executable_systems.pop_back();

        for(const auto successor_index : node.successors)
        {
            auto& successor_remaining = state.remaining[successor_index];
            --successor_remaining;
            if(successor_remaining > 0) continue;

            executable_systems.push_back(successor_index);
        }
    }

    // check if any node has remaining edges
    for(const auto& node : output.nodes)
    {
        const auto remaining = state.remaining[node.index];
        if(remaining == 0) continue;

        core::LogCallback::error(logger, "Graph is cyclic. System {} has {} unfulfilled edges left.",
                                 typeid(*node.system).name(), remaining);

        return Error::kCyclicSystemGraph;
    }


    return {};
}
