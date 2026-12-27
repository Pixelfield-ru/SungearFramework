//
// Created by stuka on 28.12.2026.
//

export module sgf.scene:serializer_specs;

import std;
import sgf.core;
import sgf.serialization;
import :active;
import :camera;
import :entity;
import :hierarchy;
import :name;
import :scene;
import :transform;

export namespace sgf::scene
{
    /// Serialize and deserialize handlers for one component type.
    /// Scene serializer looks the type up by stable hash on write and by name on read.
    struct ComponentSerializers final
    {
        using allocator_type = std::pmr::polymorphic_allocator<>;

        struct Entry final
        {
            std::string_view name;
            bool empty = false;
            core::Function<std::error_code(serialization::Serializer&, const void*)> serialize;
            core::Function<std::error_code(serialization::Serializer&, Scene&, Entity)> deserialize;
        };

        explicit ComponentSerializers(const allocator_type& alloc = {}) :
            entries_(alloc),
            names_(alloc)
        { }
        ComponentSerializers(const ComponentSerializers&) = delete;
        ComponentSerializers(ComponentSerializers&&) noexcept = default;
        ComponentSerializers& operator=(const ComponentSerializers&) = delete;
        ComponentSerializers& operator=(ComponentSerializers&&) noexcept = default;

        /// Registers T. A later bind replaces the previous handlers.
        /// Empty tags are stored as type only. Other components write a value object.
        template<Component T>
        void bind()
        {
            core::registerStableType<T>();

            const auto type = core::stableTypeHash<T>();
            const auto name = core::typeName<T>();

            entries_.insert_or_assign(type, Entry {
                .name = name,
                .empty = std::is_empty_v<T>,
                .serialize = core::Function<std::error_code(serialization::Serializer&, const void*)> {
                    [](serialization::Serializer& serializer, const void* value) -> std::error_code {
                        if constexpr(std::is_empty_v<T>)
                        {
                            return serializer.serialize(T {});
                        }
                        else
                        {
                            return serializer.serialize(*static_cast<const T*>(value));
                        }
                    }
                },
                .deserialize = core::Function<std::error_code(serialization::Serializer&, Scene&, Entity)> {
                    [](serialization::Serializer& serializer, Scene& scene, Entity entity) -> std::error_code {
                        if constexpr(std::is_empty_v<T>)
                        {
                            scene.emplace<T>(entity);
                            return {};
                        }
                        else
                        {
                            auto& component = scene.emplace<T>(entity);
                            return serializer.deserialize(component);
                        }
                    }
                }
            });
            names_.insert_or_assign(core::String { name }, type);
        }

        [[nodiscard]] const Entry* find(std::uint32_t type) const
        {
            const auto it = entries_.find(type);
            return it == entries_.end() ? nullptr : &it->second;
        }

        [[nodiscard]] const Entry* find(std::string_view name) const
        {
            const auto it = names_.find(core::String { name });
            if(it == names_.end()) return nullptr;
            return find(it->second);
        }

    private:
        core::UnorderedMap<std::uint32_t, Entry> entries_;
        core::UnorderedMap<core::String, std::uint32_t> names_;
    };

    /// Registry with the built-in scene components.
    [[nodiscard]] ComponentSerializers makeComponentSerializers();

    /// Built-in scene components. serialize(scene) uses this registry.
    [[nodiscard]] ComponentSerializers& componentSerializers();
}

namespace sgf::scene
{
    ComponentSerializers makeComponentSerializers()
    {
        ComponentSerializers value;
        value.bind<Name>();
        value.bind<TransformComponent>();
        value.bind<CameraComponent>();
        value.bind<Parent>();
        value.bind<Children>();
        value.bind<Disabled>();
        return value;
    }

    ComponentSerializers& componentSerializers()
    {
        static ComponentSerializers serializers = makeComponentSerializers();
        return serializers;
    }
}

namespace sgf::serialization
{
    template<>
    struct SerializerSpec<scene::Entity> final
    {
        static constexpr ValueType value_type = ValueType::kDirect;

        static std::error_code serialize(Serializer& serializer, scene::Entity value)
        {
            return serializer.writer()->writeUint(static_cast<std::uint32_t>(value));
        }

        static std::error_code deserialize(Serializer& serializer, scene::Entity& value)
        {
            std::uint64_t id {};
            if(const auto err = serializer.reader()->readUint(id)) return err;
            value = static_cast<scene::Entity>(static_cast<std::uint32_t>(id));
            return {};
        }
    };

    template<>
    struct SerializerSpec<scene::Name> final
    {
        static std::error_code serialize(Serializer& serializer, const scene::Name& value)
        {
            return serializer.serializeField("name", value.name);
        }

        static std::error_code deserialize(Serializer& serializer, scene::Name& value)
        {
            return serializer.deserializeField("name", value.name);
        }
    };

    template<>
    struct SerializerSpec<scene::Transform> final
    {
        static std::error_code serialize(Serializer& serializer, const scene::Transform& value)
        {
            if(const auto err = serializer.serializeField("position", value.position)) return err;
            if(const auto err = serializer.serializeField("rotation", value.rotation)) return err;
            return serializer.serializeField("scale", value.scale);
        }

        static std::error_code deserialize(Serializer& serializer, scene::Transform& value)
        {
            if(const auto err = serializer.deserializeField("position", value.position)) return err;
            if(const auto err = serializer.deserializeField("rotation", value.rotation)) return err;
            return serializer.deserializeField("scale", value.scale);
        }
    };

    template<>
    struct SerializerSpec<scene::TransformComponent> final
    {
        static std::error_code serialize(Serializer& serializer, const scene::TransformComponent& value)
        {
            return serializer.serializeField("local", value.local);
        }

        static std::error_code deserialize(Serializer& serializer, scene::TransformComponent& value)
        {
            return serializer.deserializeField("local", value.local);
        }
    };

    template<>
    struct SerializerSpec<scene::CameraComponent> final
    {
        static std::error_code serialize(Serializer& serializer, const scene::CameraComponent& value)
        {
            if(const auto err = serializer.serializeField("projection", static_cast<std::uint8_t>(value.projection))) return err;
            if(const auto err = serializer.serializeField("fov", value.fov)) return err;
            if(const auto err = serializer.serializeField("near_plane", value.near_plane)) return err;
            if(const auto err = serializer.serializeField("far_plane", value.far_plane)) return err;
            if(const auto err = serializer.serializeField("ortho_height", value.ortho_height)) return err;
            return serializer.serializeField("active", value.active);
        }

        static std::error_code deserialize(Serializer& serializer, scene::CameraComponent& value)
        {
            std::uint8_t projection {};
            if(const auto err = serializer.deserializeField("projection", projection)) return err;
            value.projection = static_cast<scene::Projection>(projection);
            if(const auto err = serializer.deserializeField("fov", value.fov)) return err;
            if(const auto err = serializer.deserializeField("near_plane", value.near_plane)) return err;
            if(const auto err = serializer.deserializeField("far_plane", value.far_plane)) return err;
            if(const auto err = serializer.deserializeField("ortho_height", value.ortho_height)) return err;
            return serializer.deserializeField("active", value.active);
        }
    };

    template<>
    struct SerializerSpec<scene::Parent> final
    {
        static std::error_code serialize(Serializer& serializer, const scene::Parent& value)
        {
            return serializer.serializeField("parent", value.parent);
        }

        static std::error_code deserialize(Serializer& serializer, scene::Parent& value)
        {
            return serializer.deserializeField("parent", value.parent);
        }
    };

    template<>
    struct SerializerSpec<scene::Children> final
    {
        static std::error_code serialize(Serializer& serializer, const scene::Children& value)
        {
            return serializer.serializeField("children", value.children);
        }

        static std::error_code deserialize(Serializer& serializer, scene::Children& value)
        {
            return serializer.deserializeField("children", value.children);
        }
    };

    template<>
    struct SerializerSpec<scene::Disabled> final
    {
        static std::error_code serialize(Serializer&, const scene::Disabled&)
        {
            return {};
        }

        static std::error_code deserialize(Serializer&, scene::Disabled&)
        {
            return {};
        }
    };

    template<>
    struct SerializerSpec<scene::Scene> final
    {
        static std::error_code serialize(Serializer& serializer, const scene::Scene& value)
        {
            return serialize(serializer, value, scene::componentSerializers());
        }

        static std::error_code serialize(
            Serializer& serializer,
            const scene::Scene& value,
            scene::ComponentSerializers& serializers)
        {
            if(const auto err = serializer.serializeField("active", value.active)) return err;

            auto* writer = serializer.writer();
            if(const auto err = writer->key("entities")) return err;
            if(const auto err = writer->beginArray()) return err;

            std::error_code err {};
            const auto* entities = value.registry_.storage<entt::entity>();
            if(!entities) return writer->endArray();

            for(const auto entity : *entities)
            {
                if(!value.registry_.valid(entity)) continue;

                if(const auto begin = writer->beginObject()) return begin;
                if(const auto id_err = serializer.serializeField("id", entity)) return id_err;
                if(const auto key_err = writer->key("components")) return key_err;
                if(const auto array_err = writer->beginArray()) return array_err;

                value.visit(entity, [&](std::uint32_t type, std::string_view name, const void* component) {
                    if(err) return;

                    const auto* entry = serializers.find(type);
                    if(!entry) return;

                    if(const auto begin_err = writer->beginObject())
                    {
                        err = begin_err;
                        return;
                    }
                    if(const auto key_err = writer->key("type"))
                    {
                        err = key_err;
                        return;
                    }
                    if(const auto name_err = writer->writeString(name))
                    {
                        err = name_err;
                        return;
                    }

                    if(!entry->empty)
                    {
                        if(const auto value_key = writer->key("value"))
                        {
                            err = value_key;
                            return;
                        }
                        if(const auto value_err = entry->serialize(serializer, component))
                        {
                            err = value_err;
                            return;
                        }
                    }

                    if(const auto end_err = writer->endObject()) err = end_err;
                });

                if(err) return err;
                if(const auto array_end = writer->endArray()) return array_end;
                if(const auto object_end = writer->endObject()) return object_end;
            }

            return writer->endArray();
        }

        static std::error_code deserialize(Serializer& serializer, scene::Scene& value)
        {
            return deserialize(serializer, value, scene::componentSerializers());
        }

        static std::error_code deserialize(
            Serializer& serializer,
            scene::Scene& value,
            scene::ComponentSerializers& serializers)
        {
            if(const auto err = serializer.deserializeField("active", value.active)) return err;

            core::Vector<scene::Entity> existing { value.allocator_ };
            for(const auto entity : value.registry_.storage<entt::entity>())
            {
                if(!value.registry_.valid(entity)) continue;
                existing.push_back(entity);
            }
            for(const auto entity : existing)
            {
                value.registry_.destroy(entity);
            }

            auto* reader = serializer.reader();
            if(const auto err = reader->field("entities")) return err;
            if(reader->kind() != FormatNode::kArray) return Error::kTypeMismatch;

            const auto entity_count = reader->size();
            for(std::size_t entity_index = 0; entity_index < entity_count; ++entity_index)
            {
                if(const auto err = reader->at(entity_index)) return err;
                if(reader->kind() != FormatNode::kObject) return Error::kTypeMismatch;

                scene::Entity id {};
                if(const auto err = serializer.deserializeField("id", id)) return err;

                const auto entity = value.registry_.create(id);
                if(entity != id) return Error::kTypeMismatch;

                if(const auto err = reader->field("components")) return err;
                if(reader->kind() != FormatNode::kArray) return Error::kTypeMismatch;

                const auto component_count = reader->size();
                for(std::size_t component_index = 0; component_index < component_count; ++component_index)
                {
                    if(const auto err = reader->at(component_index)) return err;
                    if(reader->kind() != FormatNode::kObject) return Error::kTypeMismatch;

                    std::string_view type_name;
                    if(const auto err = reader->field("type")) return err;
                    if(const auto err = reader->readString(type_name)) return err;
                    if(const auto err = reader->leave()) return err;

                    const auto* entry = serializers.find(type_name);
                    if(!entry) return Error::kUnknownType;

                    if(!entry->empty)
                    {
                        if(const auto err = reader->field("value")) return err;
                        if(const auto err = entry->deserialize(serializer, value, entity)) return err;
                        if(const auto err = reader->leave()) return err;
                    }
                    else if(const auto err = entry->deserialize(serializer, value, entity))
                    {
                        return err;
                    }

                    if(const auto err = reader->leave()) return err;
                }

                if(const auto err = reader->leave()) return err;
                if(const auto err = reader->leave()) return err;
            }

            if(const auto err = reader->leave()) return err;

            value.updateActiveInHierarchy();
            return {};
        }
    };

    template<>
    struct SerializerSpec<scene::Scenes> final
    {
        static std::error_code serialize(Serializer& serializer, const scene::Scenes& value)
        {
            return serialize(serializer, value, scene::componentSerializers());
        }

        static std::error_code serialize(
            Serializer& serializer,
            const scene::Scenes& value,
            scene::ComponentSerializers& serializers)
        {
            return serializer.serializeField("scenes", value.scenes, serializers);
        }

        static std::error_code deserialize(Serializer& serializer, scene::Scenes& value)
        {
            return deserialize(serializer, value, scene::componentSerializers());
        }

        static std::error_code deserialize(
            Serializer& serializer,
            scene::Scenes& value,
            scene::ComponentSerializers& serializers)
        {
            return serializer.deserializeField("scenes", value.scenes, serializers);
        }
    };
}
