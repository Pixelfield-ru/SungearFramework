//
// Created by stuka on 02.12.2026.
//

module sgf.render;

import std;
import sgf.core;
import sgf.rhi;
import sgf.runtime;

namespace
{
    std::error_code transitionImage(sgf::rhi::ICommandBuffer* commands, sgf::rhi::IImage& image, sgf::rhi::ImageLayout layout)
    {
        // if layout was not changed
        if(image.layout() == layout) return {};
        if(!commands) return sgf::core::Error::kUninitialized;

        // else apply a transition
        return commands->transitionImageLayout(image, layout);
    }

    std::error_code transitionUses(sgf::rhi::ICommandBuffer* commands, sgf::runtime::SystemContext& context, const sgf::render::IPass& pass)
    {
        for(const auto& use : pass.uses())
        {
            auto* slot = static_cast<sgf::render::GraphSlot*>(context.resources.erased(use.type));
            if(!slot) continue;

            if(slot->pool_key == sgf::core::typeIndex<sgf::render::GraphBuffer>())
            {
                auto* buffer_slot = static_cast<sgf::render::GraphBuffer*>(slot);
                if(!buffer_slot->buffer) return sgf::core::Error::kUninitialized;

                // check whether a buffer needs a barrier
                if(buffer_slot->access && needsBarrier(*buffer_slot->access, use.access))
                {
                    if(!commands) return sgf::core::Error::kUninitialized;
                    if(const auto error = commands->bufferBarrier(*buffer_slot->buffer,
                        bufferAccess(*buffer_slot->access, buffer_slot->type),
                        bufferAccess(use.access, buffer_slot->type)))
                    {
                        return error;
                    }
                }

                // set current access of slot
                buffer_slot->access = use.access;

                continue;
            }

            if(slot->pool_key != sgf::core::typeIndex<sgf::render::GraphImage>()) continue;

            auto* image_slot = static_cast<sgf::render::GraphImage*>(slot);
            if(!image_slot->image) return sgf::core::Error::kUninitialized;

            // get type of layout for such image access
            const auto layout = imageLayout(use.access);

            // if use is write then we must put barrier even if layout was not changed
            if(image_slot->image->layout() == layout && isWrite(use.access))
            {
                if(!commands) return sgf::core::Error::kUninitialized;
                // set barrier
                if(const auto error = commands->transitionImageLayout(*image_slot->image, layout)) return error;
                continue;
            }

            // set new layout for the image
            if(const auto error = transitionImage(commands, *image_slot->image, layout))
            {
                return error;
            }
        }

        return {};
    }
}

std::error_code sgf::render::RenderGraphScheduler::create(RenderGraphSchedulerCreateInfo create_info,
    RenderGraphScheduler& output)
{
    if(!create_info.graph) return core::Error::kInvalidArgument;
    if(!create_info.context) return core::Error::kInvalidArgument;

    output.create_info_ = std::move(create_info);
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

std::error_code sgf::render::RenderGraphScheduler::runOnce()
{
    const auto* graph = create_info_.graph;
    auto* context = create_info_.context;
    auto* commands = create_info_.commands;

    if(!graph || !graph->compiled() || !context) return core::Error::kUninitialized;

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

        // transition uses before executing the current step
        if(const auto error = transitionUses(commands, *context, *step.pass)) return error;
        if(const auto error = step.pass->execute(*context)) return error;

        for(const auto type : step.releases)
        {
            auto* slot = static_cast<GraphSlot*>(context->resources.erased(type));
            if(!slot) continue;

            // revert layout for imported images
            if(slot->imported)
            {
                if(slot->pool_key != core::typeIndex<GraphImage>()) continue;

                auto* image_slot = static_cast<GraphImage*>(slot);
                if(!image_slot->image) return core::Error::kUninitialized;
                if(const auto error = transitionImage(commands, *image_slot->image, image_slot->imported_layout))
                {
                    return error;
                }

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
