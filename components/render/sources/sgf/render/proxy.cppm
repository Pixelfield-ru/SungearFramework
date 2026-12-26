//
// Created by stuka on 15.12.2026.
//

export module sgf.render:proxy;

import std;
import sgf.rhi;
import sgf.core;
import :pass;
import :render_graph;
import :scene;

export namespace sgf::render
{
    struct ProxyCreateInfo final
    {
        const Scene* scene {};
        const RenderGraph* graph {};
        const rhi::IContext* context {};
        rhi::ILogicalDevice* device {};
        const core::LogCallback* debug_output {};
    };

    /// GPU objects for one scene drawn by one graph.
    /// One descriptor set per material per pass, plus the material parameter buffer.
    struct Proxy final
    {
        using allocator_type = std::pmr::polymorphic_allocator<>;

        explicit Proxy(const allocator_type& alloc = {});
        Proxy(std::allocator_arg_t, const allocator_type& alloc) :
            Proxy(alloc)
        { }
        Proxy(const Proxy&) = delete;
        Proxy(Proxy&&) = delete;

        /// Stores the scene and the graph, then syncs.
        [[nodiscard]] static std::error_code create(ProxyCreateInfo info, Proxy& output);

        /// Rebuilds GPU objects whose material version or graph generation changed.
        /// A skipped call keeps the previous GPU objects.
        [[nodiscard]] std::error_code sync();

        /// Set for this pass and this material index in Scene::materials.
        [[nodiscard]] rhi::IDescriptorSet* materialSet(const IPass& pass, std::uint32_t material) const noexcept;

        [[nodiscard]] allocator_type get_allocator() const noexcept
        {
            return materials_.get_allocator();
        }

        Proxy& operator=(const Proxy&) = delete;
        Proxy& operator=(Proxy&&) = delete;

    private:
        struct PassInfo final
        {
            IPass* pass {};
            const rhi::IDescriptorSetLayout* layout {};
        };

        struct MaterialGpuData final
        {
            /// Scene material version last written. Empty until the first successful write.
            std::optional<std::uint32_t> version;
            core::UniquePtr<rhi::IBuffer> parameters;
            /// Each element in the vector is a descriptor set for each pass in the render graph.
            core::Vector<core::UniquePtr<rhi::IDescriptorSet>> sets;

            explicit MaterialGpuData(const allocator_type& alloc) :
                sets(alloc)
            { }
        };

        /// Collect layouts of passes.
        [[nodiscard]] std::error_code rebuildPasses();
        [[nodiscard]] std::error_code syncMaterial(std::uint32_t index);
        [[nodiscard]] std::error_code ensureParameters(MaterialGpuData& gpu_data, const Material& material);

        ProxyCreateInfo create_info_;

        std::uint32_t graph_generation_ {};
        bool passes_ready_ = false;
        core::Vector<PassInfo> passes_;
        core::Vector<MaterialGpuData> materials_;
    };
}
