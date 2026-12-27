//
// Created by stuka on 20.12.2026.
//

module;
#include "sgf/core/utility/assert.h"
#include "sgf/serialization/macroses.h"
#include <entt/entity/registry.hpp>

export module sgf.scene:scene;

import std;
import sgf.core;
import sgf.serialization;
import :active;
import :allocator;
export import :component_bindings;
import :entity;
import :hierarchy;

namespace sgf::scene::detail
{
    using Registry = entt::basic_registry<entt::entity, Allocator<entt::entity>>;
}

export namespace sgf::scene
{
    /// Exclude list for Scene::each.
    template<typename... Ts>
    struct Exclude final
    {
    };

    /// ECS world. Owns entities and component storages.
    /// The EnTT registry stays inside this type.
    struct Scene final
    {
        SGF_SERIALIZER_AS_FRIEND();

        using allocator_type = std::pmr::polymorphic_allocator<>;

        bool active = true;

        explicit Scene(const allocator_type& alloc = {}) :
            allocator_(alloc),
            registry_(detail::Allocator<entt::entity> { allocator_.resource() }),
            types_(alloc)
        { }
        Scene(std::allocator_arg_t, const allocator_type& alloc) :
            Scene(alloc)
        { }
        Scene(const Scene&) = delete;
        Scene(Scene&& other) noexcept :
            active(other.active),
            allocator_(other.allocator_),
            registry_(std::move(other.registry_)),
            types_(std::move(other.types_))
        { }
        Scene(Scene&& other, const allocator_type& alloc) :
            active(other.active),
            allocator_(alloc),
            registry_(std::move(other.registry_)),
            types_(std::move(other.types_), alloc)
        {
            SGF_ASSERT(allocator_.resource() == other.allocator_.resource(),
                       "Scene move requires the same memory resource");
        }
        Scene(std::allocator_arg_t, const allocator_type& alloc, Scene&& other) :
            Scene(std::move(other), alloc)
        { }

        ~Scene() = default;

        [[nodiscard]] allocator_type get_allocator() const noexcept
        {
            return allocator_;
        }

        /// Creates an empty entity.
        [[nodiscard]] Entity create()
        {
            return registry_.create();
        }

        void destroy(Entity entity)
        {
            SGF_ASSERT(alive(entity), "Entity is not alive");
            registry_.destroy(entity);
        }

        [[nodiscard]] bool alive(Entity entity) const
        {
            return registry_.valid(entity);
        }

        /// Turns the entity on or off. Children keep their own Disabled tag.
        void setActive(Entity entity, bool active)
        {
            SGF_ASSERT(alive(entity), "Entity is not alive");

            if(active)
            {
                if(has<Disabled>(entity)) remove<Disabled>(entity);
            }
            else if(!has<Disabled>(entity))
            {
                emplace<Disabled>(entity);
            }

            updateActiveInHierarchy();
        }

        /// True when the entity is alive and has no Disabled tag.
        [[nodiscard]] bool entityActive(Entity entity) const
        {
            return alive(entity) && !has<Disabled>(entity);
        }

        /// True when the entity and every ancestor are active.
        [[nodiscard]] bool activeInHierarchy(Entity entity) const
        {
            auto current = entity;
            while(current != kNullEntity)
            {
                if(!entityActive(current)) return false;

                const auto* link = tryGet<Parent>(current);
                if(!link) break;

                current = link->parent;
            }

            return true;
        }

        /// Rebuilds DisabledInHierarchy from Disabled and Parent.
        void updateActiveInHierarchy()
        {
            core::Vector<Entity> entities { allocator_ };
            for(const auto entity : registry_.storage<entt::entity>())
            {
                if(!registry_.valid(entity)) continue;
                entities.push_back(entity);
            }

            for(const auto entity : entities)
            {
                const bool disabled = !activeInHierarchy(entity);
                if(disabled)
                {
                    if(!has<DisabledInHierarchy>(entity)) emplace<DisabledInHierarchy>(entity);
                }
                else if(has<DisabledInHierarchy>(entity))
                {
                    remove<DisabledInHierarchy>(entity);
                }
            }
        }

        template<Component T, typename... Args>
        decltype(auto) emplace(Entity entity, Args&&... args)
        {
            SGF_ASSERT(alive(entity), "Entity is not alive");
            SGF_ASSERT(!has<T>(entity), "Entity already has this component");

            rememberComponentType<T>();

            if constexpr(std::is_empty_v<T>)
            {
                registry_.emplace<T>(entity);
            }
            else if constexpr(std::uses_allocator_v<T, allocator_type>)
            {
                return registry_.emplace<T>(
                    entity,
                    std::make_obj_using_allocator<T>(allocator_, std::forward<Args>(args)...));
            }
            else
            {
                return registry_.emplace<T>(entity, std::forward<Args>(args)...);
            }
        }

        template<Component T>
        [[nodiscard]] decltype(auto) get(Entity entity)
        {
            SGF_ASSERT(has<T>(entity), "Entity does not have this component");
            return registry_.get<T>(entity);
        }

        template<Component T>
        [[nodiscard]] decltype(auto) get(Entity entity) const
        {
            SGF_ASSERT(has<T>(entity), "Entity does not have this component");
            return registry_.get<T>(entity);
        }

        template<Component T>
        requires (!std::is_empty_v<T>)
        [[nodiscard]] T* tryGet(Entity entity) noexcept
        {
            return registry_.try_get<T>(entity);
        }

        template<Component T>
        requires (!std::is_empty_v<T>)
        [[nodiscard]] const T* tryGet(Entity entity) const noexcept
        {
            return registry_.try_get<T>(entity);
        }

        template<Component T>
        [[nodiscard]] bool has(Entity entity) const
        {
            return registry_.all_of<T>(entity);
        }

        template<Component T>
        void remove(Entity entity)
        {
            SGF_ASSERT(has<T>(entity), "Entity does not have this component");
            registry_.remove<T>(entity);
        }

        /// Invokes fn for every entity that has Ts.
        /// Callback: void(Entity, Ts&...) or void(Ts&...).
        template<Component... Ts, typename Fn>
        requires (sizeof...(Ts) > 0)
        void each(Fn&& fn)
        {
            registry_.view<Ts...>().each(std::forward<Fn>(fn));
        }

        template<Component... Ts, typename Fn>
        requires (sizeof...(Ts) > 0)
        void each(Fn&& fn) const
        {
            registry_.view<Ts...>().each(std::forward<Fn>(fn));
        }

        /// Invokes fn for every entity that has Ts and none of Excludes.
        template<Component... Ts, Component... Excludes, typename Fn>
        requires (sizeof...(Ts) > 0 && sizeof...(Excludes) > 0)
        void each(Exclude<Excludes...>, Fn&& fn)
        {
            registry_.view<Ts...>(entt::exclude<Excludes...>).each(std::forward<Fn>(fn));
        }

        template<Component... Ts, Component... Excludes, typename Fn>
        requires (sizeof...(Ts) > 0 && sizeof...(Excludes) > 0)
        void each(Exclude<Excludes...>, Fn&& fn) const
        {
            registry_.view<Ts...>(entt::exclude<Excludes...>).each(std::forward<Fn>(fn));
        }

        /// Visits every component of entity.
        /// Callback: void(std::uint32_t type, std::string_view name, void* value).
        /// type is core::stableTypeHash of the component. value is null for empty tags.
        template<typename Fn>
        void visit(Entity entity, Fn&& fn)
        {
            SGF_ASSERT(alive(entity), "Entity is not alive");

            for(auto [id, storage] : registry_.storage())
            {
                if(!storage.contains(entity)) continue;

                const auto it = types_.find(id);
                SGF_ASSERT(it != types_.end(), "Component type is not registered");
                fn(it->second.type, it->second.name, storage.value(entity));
            }
        }

        /// Callback: void(std::uint32_t type, std::string_view name, const void* value).
        /// type is core::stableTypeHash of the component. value is null for empty tags.
        template<typename Fn>
        void visit(Entity entity, Fn&& fn) const
        {
            SGF_ASSERT(alive(entity), "Entity is not alive");

            for(auto [id, storage] : registry_.storage())
            {
                if(!storage.contains(entity)) continue;

                const auto it = types_.find(id);
                SGF_ASSERT(it != types_.end(), "Component type is not registered");
                fn(it->second.type, it->second.name, storage.value(entity));
            }
        }

        /// Visits every component of entity and calls the handler bound for its type.
        template<typename Op>
        void visit(Entity entity, const ComponentBindings<Op>& bindings, Op& op)
        {
            visit(entity, [&](std::uint32_t type, std::string_view name, void* value) {
                bindings.invoke(type, name, value, op);
            });
        }

        Scene& operator=(const Scene&) = delete;
        Scene& operator=(Scene&& other) noexcept
        {
            if(this == std::addressof(other)) return *this;

            SGF_ASSERT(allocator_.resource() == other.allocator_.resource(),
                       "Scene move requires the same memory resource");
            active = other.active;
            registry_ = std::move(other.registry_);
            types_ = std::move(other.types_);
            return *this;
        }

    private:
        struct ComponentType final
        {
            std::uint32_t type {};
            std::string_view name;
        };

        template<Component T>
        void rememberComponentType()
        {
            const auto id = entt::type_hash<T>::value();
            if(types_.contains(id)) return;

            types_.emplace(id, ComponentType {
                core::registerStableType<T>(),
                core::typeName<T>()
            });
        }

        allocator_type allocator_;
        detail::Registry registry_;
        core::UnorderedMap<entt::id_type, ComponentType> types_;
    };

    /// ECS worlds processed together. Inactive entries are skipped.
    struct Scenes final
    {
        using allocator_type = std::pmr::polymorphic_allocator<>;

        core::Vector<Scene> scenes;

        explicit Scenes(const allocator_type& alloc = {}) :
            scenes(alloc)
        { }
        Scenes(const Scenes&) = delete;
        Scenes(Scenes&&) noexcept = default;
        Scenes(Scenes&& other, const allocator_type& alloc) :
            scenes(std::move(other.scenes), alloc)
        { }

        template<typename Fn>
        void eachActive(Fn&& fn)
        {
            for(auto& scene : scenes)
            {
                if(!scene.active) continue;
                fn(scene);
            }
        }

        template<typename Fn>
        void eachActive(Fn&& fn) const
        {
            for(const auto& scene : scenes)
            {
                if(!scene.active) continue;
                fn(scene);
            }
        }

        Scenes& operator=(const Scenes&) = delete;
        Scenes& operator=(Scenes&&) noexcept = default;
    };
}
