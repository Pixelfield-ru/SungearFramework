//
// Created by stuka on 23.12.2026.
//

module sgf.app;

import std;
import sgf.core;
import sgf.render;
import sgf.rhi;
import sgf.runtime;
import sgf.scene;
import :convert;
import :render_extract_system;

namespace sgf::app
{
    std::span<const std::uint32_t> RenderExtractSystem::reads() const noexcept
    {
        return read_ids_;
    }

    std::span<const std::uint32_t> RenderExtractSystem::writes() const noexcept
    {
        return write_ids_;
    }

    std::error_code RenderExtractSystem::initialize(runtime::SystemContext& context)
    {
        if(!context.resources.hasType<render::Scene>())
        {
            context.resources.emplace<render::Scene>();
        }

        if(!context.resources.hasType<render::RenderSceneReady>())
        {
            context.resources.emplace<render::RenderSceneReady>();
        }

        if(!context.resources.hasType<RenderExtractSettings>())
        {
            context.resources.emplace<RenderExtractSettings>();
        }

        return {};
    }

    std::error_code RenderExtractSystem::execute(runtime::SystemContext& context)
    {
        auto& settings = context.resources.write<RenderExtractSettings>();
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

        ConvertResult result;
        if(const auto error = convert(info, result)) return error;

        context.resources.write<render::RenderSceneReady>().scene = std::move(result.scene);
        settings.dirty = false;

        return {};
    }
}
