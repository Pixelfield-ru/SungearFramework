//
// Created by stuka on 28.12.2026.
//

module;
#include "sgf/core/utility/assert.h"

export module sgf.scene:component_bindings;

import std;
import sgf.core;
import :entity;

export namespace sgf::scene
{
    /// Typed handlers for Scene::visit.
    /// bind stores one function per component type. visit looks it up by stable type hash.
    /// A type with no handler goes to fallback when one is set.
    template<typename Op>
    struct ComponentBindings final
    {
        using allocator_type = std::pmr::polymorphic_allocator<>;

        explicit ComponentBindings(const allocator_type& alloc = {}) :
            resource_(alloc.resource()),
            handlers_(alloc)
        { }
        ComponentBindings(std::allocator_arg_t, const allocator_type& alloc) :
            ComponentBindings(alloc)
        { }
        ComponentBindings(const ComponentBindings&) = delete;
        ComponentBindings(ComponentBindings&&) = default;
        ComponentBindings& operator=(const ComponentBindings&) = delete;
        ComponentBindings& operator=(ComponentBindings&&) = default;

        /// Stores the handler for T. A later bind replaces the previous handler.
        /// Non-empty T: void(T&, Op&). Empty tag: void(Op&).
        template<Component T, typename Fn>
        void bind(Fn&& fn)
        {
            using Stored = std::decay_t<Fn>;
            core::registerStableType<T>();

            // entt does not store empty components, so the void* data will be nullptr
            if constexpr(std::is_empty_v<T>)
            {
                static_assert(std::invocable<Stored&, Op&>, "empty component handler is void(Op&)");
                handlers_.insert_or_assign(
                    core::stableTypeHash<T>(),
                    core::Function<void(void*, Op&)> {
                        [fn = std::forward<Fn>(fn)](void*, Op& op) mutable {
                            fn(op);
                        },
                        allocator_type { resource_ }
                    });
            }
            else
            {
                static_assert(std::invocable<Stored&, T&, Op&>, "component handler is void(T&, Op&)");
                handlers_.insert_or_assign(
                    core::stableTypeHash<T>(),
                    core::Function<void(void*, Op&)> {
                        [fn = std::forward<Fn>(fn)](void* value, Op& op) mutable {
                            SGF_ASSERT(value != nullptr, "Component value is null");
                            fn(*static_cast<T*>(value), op);
                        },
                        allocator_type { resource_ }
                    });
            }
        }

        /// Called for a component whose type has no handler.
        /// void(std::uint32_t type, std::string_view name, void* value, Op&).
        template<typename Fn>
        void fallback(Fn&& fn)
        {
            using Stored = std::decay_t<Fn>;
            static_assert(
                std::invocable<Stored&, std::uint32_t, std::string_view, void*, Op&>,
                "fallback is void(std::uint32_t, std::string_view, void*, Op&)");

            fallback_ = core::Function<void(std::uint32_t, std::string_view, void*, Op&)> {
                std::forward<Fn>(fn),
                allocator_type { resource_ }
            };
        }

        void invoke(std::uint32_t type, std::string_view name, void* value, Op& op) const
        {
            if(const auto it = handlers_.find(type); it != handlers_.end())
            {
                it->second(value, op);
                return;
            }

            if(fallback_)
            {
                fallback_(type, name, value, op);
            }
        }

    private:
        std::pmr::memory_resource* resource_ {};
        core::UnorderedMap<std::uint32_t, core::Function<void(void*, Op&)>> handlers_;
        core::Function<void(std::uint32_t, std::string_view, void*, Op&)> fallback_;
    };
}
