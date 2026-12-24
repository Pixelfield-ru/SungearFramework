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
            context.resources.emplace<sgf::render::RenderSceneReady>();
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

        if(!settings.dirty && !device_changed)
        {
            return {};
        }

        if(!settings.context || !settings.device) return core::Error::kUninitialized;

        ConvertInfo info;
        info.context = settings.context;
        info.device = settings.device;
        info.cache = &cache_;
        info.source = &context.resources.read<scene::Scene>();

        const auto converted = convert(info);
        if(!converted) return converted.error();

        context.resources.write<sgf::render::RenderSceneReady>().scene = std::move(converted->scene);
        settings.dirty = false;

        return {};
    }
}
