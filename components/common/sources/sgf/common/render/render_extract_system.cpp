//
// Created by stuka on 23.12.2026.
//

module sgf.common;

import std;
import sgf.core;
import sgf.render;
import sgf.rhi;
import sgf.runtime;
import sgf.scene;
import :convert;
import :render_extract_system;

namespace sgf::common::render
{
    std::span<const std::uint32_t> ExtractSystem::reads() const noexcept
    {
        return read_ids_;
    }

    std::span<const std::uint32_t> ExtractSystem::writes() const noexcept
    {
        return write_ids_;
    }

    std::error_code ExtractSystem::initialize(runtime::SystemContext& context)
    {
        if(!context.resources.hasType<sgf::render::Scene>())
        {
            context.resources.emplace<sgf::render::Scene>();
        }

        if(!context.resources.hasType<sgf::render::RenderSceneReady>())
        {
            context.resources.emplace<sgf::render::RenderSceneReady>(context.get_allocator());
        }

        if(!context.resources.hasType<scene::Scenes>())
        {
            context.resources.emplace<scene::Scenes>(context.get_allocator());
        }

        if(!context.resources.hasType<scene::CameraReady>())
        {
            context.resources.emplace<scene::CameraReady>();
        }

        if(!context.resources.hasType<ExtractSettings>())
        {
            context.resources.emplace<ExtractSettings>();
        }

        return {};
    }

    std::error_code ExtractSystem::execute(runtime::SystemContext& context)
    {
        auto& settings = context.resources.write<ExtractSettings>();
        const bool device_changed =
            cache_.context != settings.context || cache_.device != settings.device;

        const auto allocator = context.get_allocator();
        auto& ready = context.resources.write<sgf::render::RenderSceneReady>();
        const auto& ecs_scenes = context.resources.read<scene::Scenes>().scenes;
        const bool count_changed = ready.scenes.size() != ecs_scenes.size();
        const bool reconvert = settings.dirty || device_changed || count_changed;

        if(reconvert && (!settings.context || !settings.device)) return core::Error::kUninitialized;

        ConvertInfo info;
        info.context = settings.context;
        info.device = settings.device;
        info.cache = &cache_;

        while(ready.scenes.size() > ecs_scenes.size())
        {
            ready.scenes.pop_back();
        }
        while(ready.scenes.size() < ecs_scenes.size())
        {
            ready.scenes.emplace_back();
            ready.scenes.back().scene = core::makeUnique<sgf::render::Scene>(allocator);
        }

        for(std::size_t i = 0; i < ecs_scenes.size(); ++i)
        {
            auto& slot = ready.scenes[i];
            if(!slot.scene)
            {
                slot.scene = core::makeUnique<sgf::render::Scene>(allocator);
            }

            slot.cameras.clear();
            if(!ecs_scenes[i].active)
            {
                slot.scene->materials.clear();
                slot.scene->items.clear();
                continue;
            }

            if(reconvert)
            {
                info.source = &ecs_scenes[i];
                auto converted = convert(info);
                if(!converted) return converted.error();

                *slot.scene = std::move(converted->scene);
            }

            // collect all cameras from the ecs scene
            ecs_scenes[i].each<scene::CameraComponent, scene::TransformComponent>(
                scene::Exclude<scene::DisabledInHierarchy> {},
                [&](const scene::CameraComponent& camera, const scene::TransformComponent& transform) {
                    if(!camera.active) return;

                    sgf::render::Camera extracted;
                    extracted.view = camera.view;
                    extracted.projection = camera.projection_matrix;
                    extracted.view_projection = camera.view_projection;
                    extracted.world = transform.world.model;
                    slot.cameras.push_back(extracted);
                });
        }

        if(reconvert) settings.dirty = false;

        return {};
    }
}
