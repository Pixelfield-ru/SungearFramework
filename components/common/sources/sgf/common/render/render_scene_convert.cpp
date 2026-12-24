//
// Created by stuka on 23.12.2026.
//

module;
#include <glm/mat4x4.hpp>
#include <glm/vec4.hpp>

module sgf.common;

import std;
import sgf.assets;
import sgf.core;
import sgf.render;
import sgf.rhi;
import sgf.scene;
import sgf.shading;
import :convert;
import :mesh_component;

// todo: review
namespace sgf::common::render
{
    namespace
    {
        constexpr std::uint64_t kFnvOffset = 14695981039346656037ull;
        constexpr std::uint64_t kFnvPrime = 1099511628211ull;

        void hashBytes(std::uint64_t& hash, const void* data, std::size_t size)
        {
            const auto* bytes = static_cast<const std::byte*>(data);
            for(std::size_t index = 0; index < size; ++index)
            {
                hash ^= static_cast<std::uint64_t>(bytes[index]);
                hash *= kFnvPrime;
            }
        }

        [[nodiscard]] std::uint64_t primitiveHash(const assets::Model::Primitive& primitive)
        {
            std::uint64_t hash = kFnvOffset;
            const auto type = static_cast<std::uint8_t>(primitive.type);
            hashBytes(hash, &type, sizeof(type));
            const auto vertex_count = static_cast<std::uint64_t>(primitive.vertices.size());
            const auto index_count = static_cast<std::uint64_t>(primitive.indices.size());
            hashBytes(hash, &vertex_count, sizeof(vertex_count));
            hashBytes(hash, &index_count, sizeof(index_count));
            if(!primitive.vertices.empty())
            {
                hashBytes(hash, primitive.vertices.data(), primitive.vertices.size() * sizeof(assets::Model::Vertex));
            }
            if(!primitive.indices.empty())
            {
                hashBytes(hash, primitive.indices.data(), primitive.indices.size() * sizeof(std::uint32_t));
            }
            return hash;
        }

        struct Converter final
        {
            const ConvertInfo& info;
            ConvertCache& cache;
            sgf::render::Scene& output;
            core::UnorderedMap<assets::AssetId, std::uint32_t> material_indices;

            [[nodiscard]] std::error_code ensureSampler()
            {
                if(cache.sampler) return {};

                rhi::SamplerCreateInfo sampler_info;
                sampler_info.context = info.context;
                sampler_info.logical_device = info.device;
                sampler_info.enable_anisotropy = false;
                sampler_info.max_lod = 16.0f;
                auto created = info.device->createSampler(sampler_info, cache.images.get_allocator());
                if(!created) return created.error();

                cache.sampler = std::move(*created);
                return {};
            }

            [[nodiscard]] std::error_code uploadImage(const assets::Image& image, ConvertCache::ImageGpu& gpu)
            {
                if(image.channels == 0 || image.channels > 4 || image.width == 0 || image.height == 0)
                {
                    return core::Error::kInvalidArgument;
                }

                const auto texel_count = static_cast<std::size_t>(image.width) * image.height;
                if(image.pixels.size() < texel_count * image.channels) return core::Error::kInvalidArgument;

                core::Vector<std::byte> expanded(cache.images.get_allocator());
                const std::byte* pixels = image.pixels.data();
                auto channels = image.channels;
                // add alpha channel to allow the gpu to sample the image and to set an optimal tiling for the image
                if(channels == 3)
                {
                    expanded.resize(texel_count * 4);
                    for(std::uint32_t texel = 0; texel < image.width * image.height; ++texel)
                    {
                        expanded[texel * 4 + 0] = image.pixels[texel * 3 + 0];
                        expanded[texel * 4 + 1] = image.pixels[texel * 3 + 1];
                        expanded[texel * 4 + 2] = image.pixels[texel * 3 + 2];
                        expanded[texel * 4 + 3] = std::byte { 255 };
                    }

                    pixels = expanded.data();
                    channels = 4;
                }

                const auto format = channels == 1 ? rhi::Format::kR8Unorm
                    : channels == 2 ? rhi::Format::kRg8Unorm
                    : rhi::Format::kRgba8Unorm;

                // create image
                rhi::ImageCreateInfo image_info;
                image_info.context = info.context;
                image_info.logical_device = info.device;
                image_info.type = rhi::ImageType::k2D;
                image_info.format = format;
                image_info.extent = { image.width, image.height, 1 };
                image_info.usage = rhi::ImageUsage::kTransferDst | rhi::ImageUsage::kSampled;
                auto created = info.device->createImage(image_info, cache.images.get_allocator());
                if(!created) return created.error();

                // put the data
                rhi::ImageUpdateInfo update;
                update.data = const_cast<std::byte*>(pixels);
                update.extent = image_info.extent;
                update.final_layout = rhi::ImageLayout::kShaderReadOnly;
                update.aspect = rhi::ImageAspect::kColor;
                if(const auto error = (*created)->update(update)) return error;

                gpu.view = (*created)->view();
                if(!gpu.view) return core::Error::kUnexpectedError;
                gpu.image = std::move(*created);
                gpu.width = image.width;
                gpu.height = image.height;
                gpu.channels = image.channels;

                return {};
            }

            [[nodiscard]] std::error_code ensureWhite(const rhi::IImageView*& view)
            {
                if(cache.white.view)
                {
                    view = cache.white.view;
                    return {};
                }

                const std::array<std::byte, 4> white {
                    std::byte { 255 }, std::byte { 255 }, std::byte { 255 }, std::byte { 255 }
                };
                assets::Image image(cache.images.get_allocator());
                image.width = 1;
                image.height = 1;
                image.channels = 4;
                image.pixels.assign(white.begin(), white.end());
                if(const auto error = uploadImage(image, cache.white)) return error;

                view = cache.white.view;
                return {};
            }

            [[nodiscard]] std::error_code imageView(const assets::Handle<assets::Image>& image, const rhi::IImageView*& view)
            {
                if(image.assetId() == 0 && !image) return ensureWhite(view);

                auto source = image;
                source.wait();
                if(const auto error = source.error()) return error;
                const auto* pixels = source.get();
                if(!pixels) return ensureWhite(view);

                if(const auto found = cache.images.find(image.assetId()); found != cache.images.end())
                {
                    auto& gpu = found->second;
                    if(gpu.version == source.version() &&
                       gpu.generation == source.generation() &&
                       gpu.width == pixels->width &&
                       gpu.height == pixels->height &&
                       gpu.channels == pixels->channels)
                    {
                        view = gpu.view;
                        return {};
                    }
                }

                ConvertCache::ImageGpu gpu;
                if(const auto error = uploadImage(*pixels, gpu)) return error;
                gpu.version = source.version();
                gpu.generation = source.generation();
                view = gpu.view;
                cache.images.insert_or_assign(image.assetId(), std::move(gpu));
                return {};
            }

            [[nodiscard]] std::error_code meshGpu(ConvertCache::MeshKey key,
                                                  const assets::Model::Primitive& source,
                                                  std::uint32_t version,
                                                  std::uint32_t generation,
                                                  const ConvertCache::MeshGpu*& gpu)
            {
                const auto primitive_hash = primitiveHash(source);
                if(const auto found = cache.meshes.find(key); found != cache.meshes.end())
                {
                    const auto& stored = found->second;
                    if(stored.version == version &&
                       stored.generation == generation &&
                       stored.primitive_hash == primitive_hash)
                    {
                        gpu = &stored;
                        return {};
                    }
                }

                if(source.vertices.empty() || source.type != assets::Model::PrimitiveType::kTriangles)
                {
                    cache.meshes.erase(key);
                    gpu = nullptr;
                    return {};
                }

                const auto allocator = cache.meshes.get_allocator();
                rhi::BufferCreateInfo vertex_info;
                vertex_info.context_ = info.context;
                vertex_info.logical_device_ = info.device;
                vertex_info.type = rhi::BufferType::kVertex | rhi::BufferType::kTransferDst;
                vertex_info.size = source.vertices.size() * sizeof(assets::Model::Vertex);
                vertex_info.data = const_cast<assets::Model::Vertex*>(source.vertices.data());
                auto vertices = info.device->createBuffer(vertex_info, allocator);
                if(!vertices) return vertices.error();

                core::Vector<std::uint32_t> generated(allocator);
                const auto* indices = source.indices.data();
                auto index_count = source.indices.size();
                if(index_count == 0)
                {
                    generated.resize(source.vertices.size());
                    for(std::uint32_t index = 0; index < generated.size(); ++index) generated[index] = index;
                    indices = generated.data();
                    index_count = generated.size();
                }

                rhi::BufferCreateInfo index_info;
                index_info.context_ = info.context;
                index_info.logical_device_ = info.device;
                index_info.type = rhi::BufferType::kIndex | rhi::BufferType::kTransferDst;
                index_info.size = index_count * sizeof(std::uint32_t);
                index_info.data = const_cast<std::uint32_t*>(indices);
                auto index_buffer = info.device->createBuffer(index_info, allocator);
                if(!index_buffer) return index_buffer.error();

                ConvertCache::MeshGpu stored;
                stored.index_count = static_cast<std::uint32_t>(index_count);
                stored.vertices = std::move(*vertices);
                stored.indices = std::move(*index_buffer);
                stored.version = version;
                stored.generation = generation;
                stored.primitive_hash = primitive_hash;
                cache.meshes.insert_or_assign(key, std::move(stored));
                gpu = &cache.meshes.find(key)->second;
                return {};
            }

            [[nodiscard]] std::error_code materialIndex(const assets::Handle<assets::Material>& material, std::uint32_t& index)
            {
                if(const auto error = ensureSampler()) return error;

                auto source = material;
                const assets::Material* asset {};
                if(source.assetId() != 0 || source)
                {
                    source.wait();
                    if(const auto error = source.error()) return error;
                    asset = source.get();
                }

                const auto key = asset ? source.assetId() : assets::AssetId {};
                if(const auto found = material_indices.find(key); found != material_indices.end())
                {
                    index = found->second;
                    return {};
                }

                const rhi::IImageView* white {};
                if(const auto error = ensureWhite(white)) return error;

                const auto allocator = output.get_allocator();
                sgf::render::Material created(sgf::render::ParameterList<sgf::render::BaseColor, sgf::render::Metallic, sgf::render::Roughness> {}, allocator);
                const auto color = asset ? asset->base_color : glm::vec4(1.0f);
                const auto metallic = asset ? asset->metallic : 0.0f;
                const auto roughness = asset ? asset->roughness : 1.0f;
                if(const auto error = created.setParameter<sgf::render::BaseColor>(color)) return error;
                if(const auto error = created.setParameter<sgf::render::Metallic>(metallic)) return error;
                if(const auto error = created.setParameter<sgf::render::Roughness>(roughness)) return error;
                created.alpha = asset ? asset->alpha_mode : shading::AlphaMode::kOpaque;
                created.double_sided = asset && asset->double_sided;

                for(std::size_t slot = 0; slot < shading::texture_slot_count; ++slot)
                {
                    const rhi::IImageView* view = white;
                    if(asset)
                    {
                        if(const auto error = imageView(asset->textures[slot], view)) return error;
                    }
                    created.textures[slot] = { view, cache.sampler.get() };
                }

                index = static_cast<std::uint32_t>(output.materials.size());
                output.materials.push_back(std::move(created));
                material_indices.emplace(key, index);
                return {};
            }

            [[nodiscard]] std::error_code appendPrimitive(ConvertCache::MeshKey key,
                                                          const assets::Model::Primitive& source,
                                                          const assets::Handle<assets::Material>& material,
                                                          std::uint32_t version,
                                                          std::uint32_t generation,
                                                          const glm::mat4& world)
            {
                const ConvertCache::MeshGpu* gpu {};
                if(const auto error = meshGpu(key, source, version, generation, gpu)) return error;
                if(!gpu) return {};

                std::uint32_t material_index = sgf::render::kInvalidIndex;
                if(const auto error = materialIndex(material, material_index)) return error;

                sgf::render::Item item;
                item.vertices = gpu->vertices.get();
                item.indices = gpu->indices.get();
                item.index_count = gpu->index_count;
                item.index_type = rhi::IndexType::kUint32;
                item.world = world;
                item.material = material_index;
                output.items.push_back(item);
                return {};
            }

            [[nodiscard]] std::error_code convertScene(const scene::Scene& source)
            {
                std::error_code error;
                // iterate through all entities with the MeshComponent
                source.each<MeshComponent, scene::TransformComponent>(
                    scene::Exclude<scene::DisabledInHierarchy> {},
                    [&](const MeshComponent& mesh, const scene::TransformComponent& transform) {
                        if(error || !mesh.visible) return;

                        // wait for model
                        auto model = mesh.model;
                        model.wait();
                        if(const auto model_error = model.error())
                        {
                            error = model_error;
                            return;
                        }

                        const auto* asset = model.get();
                        if(!asset || mesh.mesh >= asset->meshes.size()) return;

                        const auto& primitives = asset->meshes[mesh.mesh].primitives;
                        for(std::uint32_t primitive = 0; primitive < primitives.size(); ++primitive)
                        {
                            if(error) return;

                            const auto& source_primitive = primitives[primitive];
                            auto material = mesh.material;
                            // if mesh component does not have custom material then select the primitive's material
                            if(!material && source_primitive.material && *source_primitive.material < asset->materials.size())
                            {
                                material = asset->materials[*source_primitive.material];
                            }

                            const ConvertCache::MeshKey key {
                                model.assetId(),
                                mesh.mesh,
                                primitive,
                                true
                            };

                            error = appendPrimitive(key, source_primitive, material,
                                                    model.version(), model.generation(),
                                                    transform.world.model);
                        }
                    });

                return error;
            }

            [[nodiscard]] std::error_code convertModel(const assets::Model& model,
                                                        ConvertCache::MeshKey owner,
                                                        std::uint32_t version,
                                                        std::uint32_t generation)
            {
                const auto allocator = output.get_allocator();
                core::Vector<bool> visiting(model.nodes.size(), allocator);
                core::Vector<std::pair<std::uint32_t, glm::mat4>> stack(allocator);

                if(!model.scenes.empty())
                {
                    const auto scene_index = model.default_scene < model.scenes.size() ? model.default_scene : 0;
                    const auto& roots = model.scenes[scene_index].roots;
                    for(auto index = roots.size(); index-- > 0;)
                    {
                        stack.emplace_back(roots[index], info.root);
                    }
                }
                else
                {
                    core::Vector<bool> referenced(model.nodes.size(), allocator);
                    for(const auto& node : model.nodes)
                    {
                        for(const auto child : node.children)
                        {
                            if(child < referenced.size()) referenced[child] = true;
                        }
                    }
                    for(auto index = model.nodes.size(); index-- > 0;)
                    {
                        if(!referenced[index]) stack.emplace_back(static_cast<std::uint32_t>(index), info.root);
                    }
                }

                while(!stack.empty())
                {
                    const auto [node_index, parent] = stack.back();
                    stack.pop_back();
                    if(node_index >= model.nodes.size() || visiting[node_index]) continue;

                    visiting[node_index] = true;
                    const auto& node = model.nodes[node_index];
                    const auto world = parent * node.local;

                    if(node.mesh && *node.mesh < model.meshes.size())
                    {
                        const auto& primitives = model.meshes[*node.mesh].primitives;
                        for(std::uint32_t primitive = 0; primitive < primitives.size(); ++primitive)
                        {
                            const auto& source = primitives[primitive];
                            assets::Handle<assets::Material> material;
                            if(source.material && *source.material < model.materials.size())
                            {
                                material = model.materials[*source.material];
                            }

                            ConvertCache::MeshKey key = owner;
                            key.mesh = *node.mesh;
                            key.primitive = primitive;
                            if(const auto error = appendPrimitive(key, source, material, version, generation, world))
                            {
                                return error;
                            }
                        }
                    }

                    for(auto child = node.children.size(); child-- > 0;)
                    {
                        stack.emplace_back(node.children[child], world);
                    }
                }

                return {};
            }
        };
    }

    void ConvertCache::clear() noexcept
    {
        sampler.reset();
        white = {};
        images.clear();
        meshes.clear();
        context = nullptr;
        device = nullptr;
    }

    std::expected<ConvertResult, std::error_code> convert(const ConvertInfo& info)
    {
        ConvertResult result;

        if(!info.context || !info.device) return std::unexpected(core::Error::kInvalidArgument);

        ConvertCache& cache = info.cache ? *info.cache : result.cache;
        if(cache.context != info.context || cache.device != info.device)
        {
            cache.clear();
            cache.context = info.context;
            cache.device = info.device;
        }

        result.scene.materials.clear();
        result.scene.items.clear();

        Converter converter { info, cache, result.scene, {} };

        if(const auto* source = std::get_if<const scene::Scene*>(&info.source))
        {
            if(!*source) return std::unexpected(core::Error::kInvalidArgument);
            if(const auto err = converter.convertScene(**source))
            {
                return std::unexpected(err);
            }

            return result;
        }

        if(const auto* handle = std::get_if<assets::Handle<assets::Model>>(&info.source))
        {
            auto model = *handle;
            model.wait();
            if(const auto error = model.error()) return std::unexpected(error);
            const auto* asset = model.get();
            if(!asset) return std::unexpected(core::Error::kInvalidArgument);

            const ConvertCache::MeshKey owner { model.assetId(), 0, 0, true };
            if(const auto err = converter.convertModel(*asset, owner, model.version(), model.generation()))
            {
                return std::unexpected(err);
            }

            return result;
        }

        if(const auto* model = std::get_if<const assets::Model*>(&info.source))
        {
            if(!*model) return std::unexpected(core::Error::kInvalidArgument);
            const ConvertCache::MeshKey owner {
                static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(*model)),
                0,
                0,
                false
            };

            if(const auto err = converter.convertModel(**model, owner, 0, 0))
            {
                return std::unexpected(err);
            }

            return result;
        }

        return std::unexpected(core::Error::kInvalidArgument);
    }
}
