//
// Created by stuka on 02.12.2026.
//

module;
#include <glm/vec3.hpp>

module sgf.render;

import std;
import sgf.core;

std::error_code sgf::render::RenderGraphScheduler::create(RenderGraphSchedulerCreateInfo create_info,
    RenderGraphScheduler& output)
{
    if(!create_info.graph) return core::Error::kInvalidArgument;
    if(!create_info.context) return core::Error::kInvalidArgument;
    if(!create_info.images) return core::Error::kInvalidArgument;
    if(!create_info.create_image) return core::Error::kInvalidArgument;

    output.create_info_ = std::move(create_info);
    return {};
}

std::error_code sgf::render::RenderGraphScheduler::runOnce()
{
    const auto* graph = create_info_.graph;
    auto* context = create_info_.context;
    auto* pool = create_info_.images;

    if(!graph || !graph->compiled() || !context || !pool || !create_info_.create_image)
    {
        return core::Error::kUninitialized;
    }

    core::UnorderedMap<std::uint32_t, PooledImage*> held;

    for(const auto& step : graph->steps())
    {
        // acquire resources from pools
        for(const auto type : step.acquires)
        {
            auto* slot = graphImage(context->resources.erased(type));
            if(!slot || slot->imported) continue;

            if(slot->extent.x == 0 || slot->extent.y == 0) return core::Error::kInvalidArgument;

            auto* pooled = pool->acquire([&](const PooledImage& item) {
                const auto* image = item.image.get();
                return image
                    && image->valid()
                    && image->extent() == slot->extent
                    && image->format() == slot->format
                    && image->usage() == slot->usage;
            });

            if(!pooled)
            {
                auto created = create_info_.create_image(*slot);
                if(!created) return created.error();

                PooledImage stored;
                stored.image = std::move(*created);
                if(!stored.image) return core::Error::kInvalidArgument;

                pooled = &pool->add(std::move(stored));
            }

            slot->image = pooled->image.get();
            slot->view = slot->image->view();
            held.emplace(type, pooled);
        }

        // execute pass
        if(const auto error = step.pass->execute(*context)) return error;

        // release resource that are can be released
        for(const auto type : step.releases)
        {
            auto* slot = graphImage(context->resources.erased(type));
            if(!slot || slot->imported) continue;

            const auto it = held.find(type);
            if(it == held.end()) return core::Error::kUninitialized;

            pool->release(it->second);
            slot->image = nullptr;
            slot->view = nullptr;
            held.erase(it);
        }
    }

    return {};
}
