//
// Created by stuka on 15.12.2026.
//

module sgf.render;

import std;
import sgf.core;
import sgf.rhi;

sgf::render::Proxy::Proxy(const allocator_type& alloc) :
    passes_(alloc),
    materials_(alloc)
{ }

std::error_code sgf::render::Proxy::create(ProxyCreateInfo info, Proxy& output)
{
    if(!info.scene || !info.graph || !info.context || !info.device) return core::Error::kInvalidArgument;

    output.create_info_ = std::move(info);
    output.passes_.clear();
    output.materials_.clear();
    output.passes_ready_ = false;
    output.graph_generation_ = 0;

    return output.sync();
}

std::error_code sgf::render::Proxy::rebuildPasses()
{
    passes_.clear();

    for(auto* pass : create_info_.graph->passes())
    {
        if(!pass) return core::Error::kUninitialized;

        const auto* layout = pass->materialLayout();
        if(!layout) continue;

        passes_.push_back(PassInfo { pass, layout });
    }

    for(auto& material : materials_)
    {
        material.version.reset();
        material.sets.clear();
    }

    graph_generation_ = create_info_.graph->generation();
    passes_ready_ = true;
    return {};
}

std::error_code sgf::render::Proxy::ensureParameters(MaterialGpuData& gpu_data, const Material& material)
{
    const auto& parameters_data = material.parametersData();
    const auto bytes_count = parameters_data.size();
    if(bytes_count == 0)
    {
        // we dont have params. destroy buffer
        gpu_data.parameters.reset();
        return {};
    }

    auto* bytes = const_cast<std::byte*>(parameters_data.data());

    // if buffer already exists
    if(gpu_data.parameters && gpu_data.parameters->size() == bytes_count)
    {
        return gpu_data.parameters->update(bytes, 0, bytes_count);
    }

    rhi::BufferCreateInfo info;
    info.context_ = create_info_.context;
    info.logical_device_ = create_info_.device;
    info.type = rhi::BufferType::kUniform | rhi::BufferType::kTransferDst;
    info.size = bytes_count;
    info.data = bytes;

    // create new buffer with size and params
    auto created = create_info_.device->createBuffer(info, get_allocator());
    if(!created) return created.error();

    gpu_data.parameters = std::move(*created);
    return {};
}

std::error_code sgf::render::Proxy::syncMaterial(std::uint32_t index)
{
    auto& gpu_data = materials_[index];
    const auto& material = create_info_.scene->materials[index];

    if(gpu_data.version && *gpu_data.version == material.version && gpu_data.sets.size() == passes_.size())
    {
        return {};
    }

    if(const auto error = ensureParameters(gpu_data, material)) return error;

    // create sets for passes
    if(gpu_data.sets.size() != passes_.size())
    {
        gpu_data.sets.clear();
        gpu_data.sets.reserve(passes_.size());

        for(const auto& pass_info : passes_)
        {
            rhi::DescriptorSetCreateInfo info;
            info.context = create_info_.context;
            info.logical_device = create_info_.device;
            info.layout = pass_info.layout;

            auto created = create_info_.device->createDescriptorSet(info, get_allocator());
            if(!created) return created.error();

            gpu_data.sets.push_back(std::move(*created));
        }
    }

    for(std::size_t pass_index = 0; pass_index < passes_.size(); ++pass_index)
    {
        // write material & texture bindings
        if(const auto error = passes_[pass_index].pass->writeMaterial(material, gpu_data.parameters.get(), *gpu_data.sets[pass_index]))
        {
            return error;
        }
    }

    // set actual version of material
    gpu_data.version = material.version;
    return {};
}

std::error_code sgf::render::Proxy::sync()
{
    if(!create_info_.scene || !create_info_.graph || !create_info_.graph->compiled() || !create_info_.context || !
       create_info_.device) return core::Error::kUninitialized;

    if(!passes_ready_ || create_info_.graph->generation() != graph_generation_)
    {
        if(const auto error = rebuildPasses()) return error;
    }

    const auto count = create_info_.scene->materials.size();
    // remove unnecessary materials
    while(materials_.size() > count) materials_.pop_back();

    // emplace new materials
    while(materials_.size() < count)
    {
        materials_.emplace_back(get_allocator());
    }

    for(std::uint32_t index = 0; index < count; ++index)
    {
        if(const auto error = syncMaterial(index)) return error;
    }

    return {};
}

sgf::rhi::IDescriptorSet* sgf::render::Proxy::materialSet(const IPass& pass, std::uint32_t material) const noexcept
{
    if(material >= materials_.size()) return nullptr;

    const auto& sets = materials_[material].sets;
    const auto count = std::min(passes_.size(), sets.size());

    for(std::size_t index = 0; index < count; ++index)
    {
        if(passes_[index].pass == &pass) return sets[index].get();
    }

    return nullptr;
}
