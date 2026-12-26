//
// Created by stuka on 27.12.2026.
//

export module sgf.common:simple_render_pipeline;

import std;
import sgf.render;
import :render_info;

export namespace sgf::common::render
{
    struct SimpleRenderPipeline : sgf::render::IPipeline
    {
    protected:
        [[nodiscard]] std::error_code createPasses(core::Vector<core::UniquePtr<sgf::render::IPass>>& passes) override;
    };

}
