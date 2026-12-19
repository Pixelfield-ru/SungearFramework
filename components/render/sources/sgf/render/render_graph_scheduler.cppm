//
// Created by stuka on 02.12.2026.
//

export module sgf.render:render_graph_scheduler;

import std;
import sgf.runtime;
import sgf.rhi;
import sgf.core;
import :graph_slot;
import :pass;
import :render_graph;

export namespace sgf::render
{
    struct RenderGraphSchedulerCreateInfo final
    {
        const RenderGraph* graph {};
        runtime::SystemContext* context {};
        const core::LogCallback* debug_output {};
    };

    /// Records one frame of a compiled render graph.
    /// Pools are registered with addPool, one registration per slot kind.
    struct RenderGraphScheduler final
    {
        using allocator_type = std::pmr::polymorphic_allocator<>;

        explicit RenderGraphScheduler(const allocator_type& alloc = {}) :
            pools_(alloc)
        { }
        RenderGraphScheduler(const RenderGraphScheduler&) = delete;
        RenderGraphScheduler(RenderGraphScheduler&&) = delete;

        /// Registers the pool used by every slot of kind Slot.
        /// create returns a pooled object that matches the slot request.
        template<class Slot, class Pooled, class Create>
        requires GraphPoolSlot<Slot, Pooled>
            && std::constructible_from<
                std::function<std::expected<Pooled, std::error_code>(const Slot&)>,
                Create&&>
        [[nodiscard]] std::error_code addPool(core::Pool<Pooled>* pool, Create&& create)
        {
            if(!pool) return core::Error::kInvalidArgument;

            using CreateFn = std::function<std::expected<Pooled, std::error_code>(const Slot&)>;
            CreateFn create_fn(std::forward<Create>(create));
            if(!create_fn) return core::Error::kInvalidArgument;

            static const auto key = core::typeIndex<Slot>();
            if(findPool(key)) return core::Error::kInvalidArgument;

            PoolOps ops;
            ops.key = key;
            ops.acquire = [pool, create_fn = std::move(create_fn)](void* object, void*& held) -> std::error_code {
                auto* slot = static_cast<GraphSlot*>(object);
                if(const auto error = slot->validate()) return error;

                auto* typed = static_cast<Slot*>(object);
                auto* pooled = pool->acquire([&](const Pooled& item) {
                    return typed->matches(item);
                });

                if(!pooled)
                {
                    auto created = create_fn(*typed);
                    if(!created) return created.error();
                    if(!typed->matches(*created)) return core::Error::kInvalidArgument;

                    pooled = &pool->add(std::move(*created));
                }

                typed->bind(*pooled);
                held = pooled;
                return {};
            };
            ops.release = [pool](void* object, void* held) -> std::error_code {
                if(!held) return core::Error::kUninitialized;

                pool->release(static_cast<Pooled*>(held));
                static_cast<GraphSlot*>(object)->unbind();
                return {};
            };

            pools_.push_back(std::move(ops));
            return {};
        }

        /// True after create has stored the graph and the context.
        [[nodiscard]] bool ready() const noexcept
        {
            return ready_;
        }

        /// commands is already begun. Barriers and passes are recorded into it.
        [[nodiscard]] std::error_code runOnce(rhi::ICommandBuffer* commands);

        [[nodiscard]] allocator_type get_allocator() const noexcept
        {
            return pools_.get_allocator();
        }

        RenderGraphScheduler& operator=(const RenderGraphScheduler&) = delete;
        RenderGraphScheduler& operator=(RenderGraphScheduler&&) = delete;

        [[nodiscard]] static std::error_code create(RenderGraphSchedulerCreateInfo create_info, RenderGraphScheduler& output);

    private:
        struct PoolOps final
        {
            std::uint32_t key {};
            std::function<std::error_code(void* slot, void*& held)> acquire;
            std::function<std::error_code(void* slot, void* held)> release;
        };

        [[nodiscard]] PoolOps* findPool(std::uint32_t key) noexcept;

        RenderGraphSchedulerCreateInfo create_info_ {};
        core::Vector<PoolOps> pools_;
        bool ready_ = false;
    };
}