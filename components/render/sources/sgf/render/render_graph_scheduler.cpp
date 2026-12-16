//
// Created by stuka on 02.12.2026.
//

module sgf.render;

import std;
import sgf.core;
import sgf.rhi;
import sgf.runtime;

std::error_code sgf::render::RenderGraphScheduler::create(RenderGraphSchedulerCreateInfo create_info,
    RenderGraphScheduler& output)
{
    if(!create_info.graph) return core::Error::kInvalidArgument;
    if(!create_info.context) return core::Error::kInvalidArgument;

    output.create_info_ = std::move(create_info);
    output.ready_ = true;
    return {};
}

sgf::render::RenderGraphScheduler::PoolOps* sgf::render::RenderGraphScheduler::findPool(std::uint32_t key) noexcept
{
    for(auto& ops : pools_)
    {
        if(ops.key == key) return &ops;
    }

    return nullptr;
}

std::error_code sgf::render::RenderGraphScheduler::runOnce(rhi::ICommandBuffer* commands)
{
    const auto* graph = create_info_.graph;
    auto* context = create_info_.context;

    if(!commands) return core::Error::kInvalidArgument;
    if(!ready_ || !graph || !graph->compiled() || !context) return core::Error::kUninitialized;

    struct Held
    {
        PoolOps* ops {};
        void* object {};
    };

    std::byte stack[core::stack_optimal_size];
    std::pmr::monotonic_buffer_resource stack_resource(stack, sizeof(stack));

    // save ops to unordered map to release resource from pool earlier if current step releases resource
    core::UnorderedMap<std::uint32_t, Held> held(&stack_resource);

    for(const auto& step : graph->steps())
    {
        for(const auto type : step.acquires)
        {
            auto* slot = static_cast<GraphSlot*>(context->resources.erased(type));
            if(!slot || slot->imported) continue;

            auto* ops = findPool(slot->pool_key);
            if(!ops) return core::Error::kUninitialized;

            // acquire resource for the current step
            void* object {};
            if(const auto error = ops->acquire(slot, object)) return error;

            const auto [it, inserted] = held.emplace(type, Held { ops, object });
            if(!inserted) return core::Error::kUnexpectedError;
        }

        for(const auto& use : step.pass->uses())
        {
            auto* used = static_cast<GraphSlot*>(context->resources.erased(use.type));
            if(!used) continue;
            if(const auto error = used->barrier(commands, use.access)) return error;
        }

        if(const auto error = step.pass->execute(*context)) return error;

        for(const auto type : step.releases)
        {
            auto* slot = static_cast<GraphSlot*>(context->resources.erased(type));
            if(!slot) continue;

            if(slot->imported)
            {
                if(const auto error = slot->restore(commands)) return error;
                continue;
            }

            const auto it = held.find(type);
            if(it == held.end()) return core::Error::kUninitialized;

            // release resource after the current step
            if(const auto error = it->second.ops->release(slot, it->second.object)) return error;
            held.erase(it);
        }
    }

    return {};
}
