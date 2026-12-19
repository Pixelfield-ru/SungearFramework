//
// Created by stuka on 16.12.2026.
//

module sgf.render;

import std;
import sgf.core;
import sgf.rhi;
import sgf.runtime;

sgf::render::IPipeline::IPipeline(const allocator_type& alloc) :
    passes_(alloc),
    graph_(alloc),
    context_(alloc),
    scheduler_(alloc)
{
    context_.resources.emplace<Frame>();
}

std::error_code sgf::render::IPipeline::build(const core::LogCallback* debug_output)
{
    if(!debug_output) return core::Error::kInvalidArgument;

    debug_output_ = debug_output;

    if(const auto error = prepareContext(context_)) return error;

    core::Vector<core::UniquePtr<IPass>> created(get_allocator());
    if(const auto error = createPasses(created)) return error;

    core::Vector<IPass*> pointers(get_allocator());
    pointers.reserve(created.size());
    for(auto& pass : created)
    {
        if(!pass) return core::Error::kInvalidArgument;
        pointers.push_back(pass.get());
    }

    RenderGraphBuildInfo info;
    info.passes = pointers;
    info.context = &context_;
    info.debug_output = debug_output;

    if(const auto error = RenderGraph::build(info, graph_)) return error;

    passes_ = std::move(created);

    if(scheduler_.ready()) return {};

    RenderGraphSchedulerCreateInfo scheduler_info;
    scheduler_info.graph = &graph_;
    scheduler_info.context = &context_;
    scheduler_info.debug_output = debug_output_;

    return RenderGraphScheduler::create(scheduler_info, scheduler_);
}

std::error_code sgf::render::IPipeline::run(const Frame& frame)
{
    if(!graph_.compiled() || !scheduler_.ready()) return core::Error::kUninitialized;
    if(!frame.commands) return core::Error::kInvalidArgument;

    context_.resources.write<Frame>() = frame;
    return scheduler_.runOnce(frame.commands);
}
