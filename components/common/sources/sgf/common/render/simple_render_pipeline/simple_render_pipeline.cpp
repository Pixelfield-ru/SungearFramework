//
// Created by stuka on 27.12.2026.
//

module sgf.common;

import :simple_render_pipeline;

std::error_code sgf::common::render::SimpleRenderPipeline::createPasses(
    core::Vector<core::UniquePtr<sgf::render::IPass>>& passes)
{
    /*passes.push_back(core::makeUnique<GeometryPass>(passes.get_allocator()));
    passes.push_back(core::makeUnique<PresentPass>(passes.get_allocator()));*/

    return {};
}
