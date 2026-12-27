//
// Created by stuka on 31.10.2026.
//

module;
#include <glm/gtc/quaternion.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

export module sgf.serialization:spec.fwd.std;

import std;
import sgf.core;
import :errors;
import :spec.serializer_spec;
import :serializer;

export namespace sgf::serialization
{
    template<typename CharT, typename AllocatorT>
    struct SerializerSpec<std::basic_string<CharT, std::char_traits<CharT>, AllocatorT>> final
    {
        using value_t = std::basic_string<CharT, std::char_traits<CharT>, AllocatorT>;

        static constexpr ValueType value_type = ValueType::kDirect;

        template<typename... ArgsT>
        static std::error_code serialize(Serializer& serializer, const value_t& value, ArgsT&&... args)
        {
            return serializer.writer()->writeString(value);
        }

        template<typename... ArgsT>
        static std::error_code deserialize(Serializer& serializer, value_t& value, ArgsT&&... args)
        {
            std::string_view tmp;
            if(const auto err = serializer.reader()->readString(tmp)) return err;

            value = { tmp.data(), tmp.size() };
            return {};
        }
    };

    template<typename IntegralT>
    requires(std::is_integral_v<IntegralT>)
    struct SerializerSpec<IntegralT> final
    {
        static constexpr ValueType value_type = ValueType::kDirect;
        template<typename... ArgsT>
        static std::error_code serialize(Serializer& serializer, IntegralT value, ArgsT&&... args)
        {
            auto* writer = serializer.writer();

            if(std::is_signed_v<IntegralT>)
            {
                return writer->writeInt(value);
            }

            return writer->writeUint(value);
        }

        template<typename... ArgsT>
        static std::error_code deserialize(Serializer& serializer, IntegralT& value, ArgsT&&... args)
        {
            auto* reader = serializer.reader();

            if(std::is_signed_v<IntegralT>)
            {
                std::int64_t tmp {};
                if(const auto err = reader->readInt(tmp)) return err;

                value = tmp;
                return {};
            }

            std::uint64_t tmp {};
            if(const auto err = reader->readUint(tmp)) return err;

            value = tmp;
            return {};
        }
    };

    template<typename FloatingT>
    requires(std::is_floating_point_v<FloatingT>)
    struct SerializerSpec<FloatingT> final
    {
        static constexpr ValueType value_type = ValueType::kDirect;
        template<typename... ArgsT>
        static std::error_code serialize(Serializer& serializer, FloatingT value, ArgsT&&... args)
        {
            return serializer.writer()->writeFloat(value);
        }

        template<typename... ArgsT>
        static std::error_code deserialize(Serializer& serializer, FloatingT& value, ArgsT&&... args)
        {
            double tmp {};
            if(const auto err = serializer.reader()->readFloat(tmp)) return err;

            value = tmp;
            return {};
        }
    };

    template<>
    struct SerializerSpec<bool> final
    {
        static constexpr ValueType value_type = ValueType::kDirect;
        template<typename... ArgsT>
        static std::error_code serialize(Serializer& serializer, bool value, ArgsT&&... args)
        {
            return serializer.writer()->writeBool(value);
        }

        template<typename... ArgsT>
        static std::error_code deserialize(Serializer& serializer, bool& value, ArgsT&&... args)
        {
            return serializer.reader()->readBool(value);
        }
    };

    template<typename T, typename AllocatorT>
    struct SerializerSpec<std::vector<T, AllocatorT>> final
    {
        using value_t = std::vector<T, AllocatorT>;

        static constexpr ValueType value_type = ValueType::kArray;

        template<typename... ArgsT>
        static std::error_code serialize(Serializer& serializer, const value_t& value, ArgsT&&... args)
        {
            for(const auto& e : value)
            {
                if(const auto err = serializer.serialize(e, std::forward<ArgsT>(args)...))
                {
                    return err;
                }
            }

            return {};
        }

        template<typename... ArgsT>
        static std::error_code deserialize(Serializer& serializer, value_t& value, ArgsT&&... args)
        {
            auto* reader = serializer.reader();
            if(reader->kind() != FormatNode::kArray) return Error::kTypeMismatch;

            const auto count = reader->size();
            value.clear();
            value.reserve(count);

            for(std::size_t index = 0; index < count; ++index)
            {
                if(const auto error = reader->at(index)) return error;

                value.emplace_back();
                if(const auto error = serializer.deserialize(value.back(), std::forward<ArgsT>(args)...))
                    return error;

                if(const auto error = reader->leave()) return error;
            }

            return {};
        }
    };

    template<typename T>
    struct SerializerSpec<T*> final
    {
        static constexpr ValueType value_type = ValueType::kDirect;
        template<typename... ArgsT>
        static std::error_code serialize(Serializer& serializer, T* const& value, ArgsT&&... args)
        {
            return serializer.serialize(*value, std::forward<ArgsT>(args)...);
        }

        template<typename... ArgsT>
        static std::error_code deserialize(Serializer& serializer, T*& value, ArgsT&&... args)
        {
            auto object = serializer.deserializePolymorphic<std::remove_cv_t<T>>(std::forward<ArgsT>(args)...);
            if(!object) return object.error();

            value = static_cast<T*>(object->release());

            return {};
        }
    };

    template<typename T>
    struct SerializerSpec<std::optional<T>> final
    {
        static constexpr ValueType value_type = ValueType::kDirect;

        template<typename... ArgsT>
        static std::error_code serialize(Serializer& serializer, const std::optional<T>& value, ArgsT&&... args)
        {
            if(!value) return serializer.writer()->writeNull();
            return serializer.serialize(*value, std::forward<ArgsT>(args)...);
        }

        template<typename... ArgsT>
        static std::error_code deserialize(Serializer& serializer, std::optional<T>& value, ArgsT&&... args)
        {
            if(serializer.reader()->kind() == FormatNode::kNull)
            {
                value.reset();
                return {};
            }

            if(!value) value.emplace();
            return serializer.deserialize(*value, std::forward<ArgsT>(args)...);
        }
    };

    template<typename T>
    struct SerializerSpec<std::atomic<T>> final
    {
        static constexpr ValueType value_type = ValueType::kDirect;

        template<typename... ArgsT>
        static std::error_code serialize(Serializer& serializer, const std::atomic<T>& value, ArgsT&&... args)
        {
            return serializer.serialize(value.load(), std::forward<ArgsT>(args)...);
        }

        template<typename... ArgsT>
        static std::error_code deserialize(Serializer& serializer, std::atomic<T>& value, ArgsT&&... args)
        {
            T stored {};
            if(const auto err = serializer.deserialize(stored, std::forward<ArgsT>(args)...)) return err;

            value.store(std::move(stored));
            return {};
        }
    };

    template<typename T, typename Deleter>
    requires(!std::is_array_v<T>)
    struct SerializerSpec<std::unique_ptr<T, Deleter>> final
    {
        using value_t = std::remove_cv_t<T>;

        static constexpr ValueType value_type = ValueType::kDirect;

        template<typename... ArgsT>
        static std::error_code serialize(Serializer& serializer, const std::unique_ptr<T, Deleter>& value, ArgsT&&... args)
        {
            if(!value) return serializer.writer()->writeNull();
            return serializer.serialize(*value, std::forward<ArgsT>(args)...);
        }

        template<typename... ArgsT>
        static std::error_code deserialize(Serializer& serializer, std::unique_ptr<T, Deleter>& value, ArgsT&&... args)
        {
            auto created = create(serializer, std::forward<ArgsT>(args)...);
            if(!created) return created.error();

            if constexpr(std::is_same_v<Deleter, core::MemoryResourceDeleter<value_t>>)
            {
                value = std::move(*created);
            }
            else
            {
                value.reset(created->release());
            }

            return {};
        }

    private:
        template<typename... ArgsT>
        static std::expected<core::UniquePtr<value_t>, std::error_code> create(Serializer& serializer, ArgsT&&... args)
        {
            if(serializer.reader()->kind() == FormatNode::kNull)
                return core::UniquePtr<value_t>{};

            if constexpr(std::is_polymorphic_v<value_t>)
            {
                auto object = serializer.deserializePolymorphic<value_t>(std::forward<ArgsT>(args)...);
                if(!object) return std::unexpected(object.error());

                return std::move(*object).template adopt<value_t>();
            }
            else
            {
                auto object = core::makeUnique<value_t>(serializer.get_allocator());
                if(const auto err = serializer.deserialize(*object, std::forward<ArgsT>(args)...))
                    return std::unexpected(err);

                return std::move(object);
            }
        }
    };

    template<typename T>
    requires(!std::is_array_v<T>)
    struct SerializerSpec<std::shared_ptr<T>> final
    {
        using value_t = std::remove_cv_t<T>;

        static constexpr ValueType value_type = ValueType::kDirect;

        template<typename... ArgsT>
        static std::error_code serialize(Serializer& serializer, const std::shared_ptr<T>& value, ArgsT&&... args)
        {
            if(!value) return serializer.writer()->writeNull();
            return serializer.serialize(*value, std::forward<ArgsT>(args)...);
        }

        template<typename... ArgsT>
        static std::error_code deserialize(Serializer& serializer, std::shared_ptr<T>& value, ArgsT&&... args)
        {
            if(serializer.reader()->kind() == FormatNode::kNull)
            {
                value.reset();
                return {};
            }

            std::expected<core::UniquePtr<value_t>, std::error_code> created;

            if constexpr(std::is_polymorphic_v<value_t>)
            {
                auto object = serializer.deserializePolymorphic<value_t>(std::forward<ArgsT>(args)...);
                if(!object) return object.error();

                created = std::move(*object).template adopt<value_t>();
            }
            else
            {
                auto object = core::makeUnique<value_t>(serializer.get_allocator());
                if(const auto err = serializer.deserialize(*object, std::forward<ArgsT>(args)...))
                    return err;

                created = std::move(object);
            }

            if(!*created)
            {
                value.reset();
                return {};
            }

            auto owned = std::move(*created);
            auto deleter = owned.get_deleter();
            auto* const raw = owned.release();

            value = std::shared_ptr<value_t>(raw, deleter, serializer.get_allocator());

            return {};
        }
    };

    template<>
    struct SerializerSpec<std::filesystem::path> final
    {
        static constexpr ValueType value_type = ValueType::kDirect;

        template<typename... ArgsT>
        static std::error_code serialize(Serializer& serializer, const std::filesystem::path& value, ArgsT&&... args)
        {
            const auto text = value.generic_string();
            return serializer.writer()->writeString(text);
        }

        template<typename... ArgsT>
        static std::error_code deserialize(Serializer& serializer, std::filesystem::path& value, ArgsT&&... args)
        {
            std::string_view text;
            if(const auto err = serializer.reader()->readString(text)) return err;

            value = text;
            return {};
        }
    };

    template<typename First, typename Second>
    struct SerializerSpec<std::pair<First, Second>> final
    {
        static constexpr ValueType value_type = ValueType::kArray;

        template<typename... ArgsT>
        static std::error_code serialize(Serializer& serializer, const std::pair<First, Second>& value, ArgsT&&... args)
        {
            if(const auto err = serializer.serialize(value.first, std::forward<ArgsT>(args)...)) return err;
            return serializer.serialize(value.second, std::forward<ArgsT>(args)...);
        }

        template<typename... ArgsT>
        static std::error_code deserialize(Serializer& serializer, std::pair<First, Second>& value, ArgsT&&... args)
        {
            auto* reader = serializer.reader();
            if(reader->kind() != FormatNode::kArray || reader->size() != 2) return Error::kTypeMismatch;

            if(const auto err = reader->at(0)) return err;
            if(const auto err = serializer.deserialize(value.first, std::forward<ArgsT>(args)...)) return err;
            if(const auto err = reader->leave()) return err;

            if(const auto err = reader->at(1)) return err;
            if(const auto err = serializer.deserialize(value.second, std::forward<ArgsT>(args)...)) return err;

            return reader->leave();
        }
    };

    template<typename Key, typename Compare, typename Allocator>
    struct SerializerSpec<std::set<Key, Compare, Allocator>> final
    {
        using value_t = std::set<Key, Compare, Allocator>;

        static constexpr ValueType value_type = ValueType::kArray;

        template<typename... ArgsT>
        static std::error_code serialize(Serializer& serializer, const value_t& value, ArgsT&&... args)
        {
            for(const auto& element : value)
            {
                if(const auto err = serializer.serialize(element, std::forward<ArgsT>(args)...))
                    return err;
            }

            return {};
        }

        template<typename... ArgsT>
        static std::error_code deserialize(Serializer& serializer, value_t& value, ArgsT&&... args)
        {
            auto* reader = serializer.reader();
            if(reader->kind() != FormatNode::kArray) return Error::kTypeMismatch;

            const auto count = reader->size();
            value.clear();

            for(std::size_t index = 0; index < count; ++index)
            {
                if(const auto err = reader->at(index)) return err;

                Key element{};
                if(const auto err = serializer.deserialize(element, std::forward<ArgsT>(args)...))
                    return err;

                if(const auto err = reader->leave()) return err;

                value.insert(std::move(element));
            }

            return {};
        }
    };

    template<typename Key, typename Hash, typename KeyEqual, typename Allocator>
    struct SerializerSpec<std::unordered_set<Key, Hash, KeyEqual, Allocator>> final
    {
        using value_t = std::unordered_set<Key, Hash, KeyEqual, Allocator>;

        static constexpr ValueType value_type = ValueType::kArray;

        template<typename... ArgsT>
        static std::error_code serialize(Serializer& serializer, const value_t& value, ArgsT&&... args)
        {
            for(const auto& element : value)
            {
                if(const auto err = serializer.serialize(element, std::forward<ArgsT>(args)...))
                    return err;
            }

            return {};
        }

        template<typename... ArgsT>
        static std::error_code deserialize(Serializer& serializer, value_t& value, ArgsT&&... args)
        {
            auto* reader = serializer.reader();
            if(reader->kind() != FormatNode::kArray) return Error::kTypeMismatch;

            const auto count = reader->size();
            value.clear();
            value.reserve(count);

            for(std::size_t index = 0; index < count; ++index)
            {
                if(const auto err = reader->at(index)) return err;

                Key element{};
                if(const auto err = serializer.deserialize(element, std::forward<ArgsT>(args)...))
                    return err;

                if(const auto err = reader->leave()) return err;

                value.insert(std::move(element));
            }

            return {};
        }
    };

    template<typename Key, typename T, typename Compare, typename Allocator>
    struct SerializerSpec<std::map<Key, T, Compare, Allocator>> final
    {
        using value_t = std::map<Key, T, Compare, Allocator>;

        static constexpr ValueType value_type = ValueType::kArray;

        template<typename... ArgsT>
        static std::error_code serialize(Serializer& serializer, const value_t& value, ArgsT&&... args)
        {
            for(const auto& element : value)
            {
                if(const auto err = serializer.serialize(element, std::forward<ArgsT>(args)...))
                    return err;
            }

            return {};
        }

        template<typename... ArgsT>
        static std::error_code deserialize(Serializer& serializer, value_t& value, ArgsT&&... args)
        {
            auto* reader = serializer.reader();
            if(reader->kind() != FormatNode::kArray) return Error::kTypeMismatch;

            const auto count = reader->size();
            value.clear();

            for(std::size_t index = 0; index < count; ++index)
            {
                if(const auto err = reader->at(index)) return err;

                std::pair<Key, T> element {};
                if(const auto err = serializer.deserialize(element, std::forward<ArgsT>(args)...))
                    return err;

                if(const auto err = reader->leave()) return err;

                value.emplace(std::move(element.first), std::move(element.second));
            }

            return {};
        }
    };

    template<typename Key, typename T, typename Hash, typename KeyEqual, typename Allocator>
    struct SerializerSpec<std::unordered_map<Key, T, Hash, KeyEqual, Allocator>> final
    {
        using value_t = std::unordered_map<Key, T, Hash, KeyEqual, Allocator>;

        static constexpr ValueType value_type = ValueType::kArray;

        template<typename... ArgsT>
        static std::error_code serialize(Serializer& serializer, const value_t& value, ArgsT&&... args)
        {
            for(const auto& element : value)
            {
                if(const auto err = serializer.serialize(element, std::forward<ArgsT>(args)...))
                    return err;
            }

            return {};
        }

        template<typename... ArgsT>
        static std::error_code deserialize(Serializer& serializer, value_t& value, ArgsT&&... args)
        {
            auto* reader = serializer.reader();
            if(reader->kind() != FormatNode::kArray) return Error::kTypeMismatch;

            const auto count = reader->size();
            value.clear();
            value.reserve(count);

            for(std::size_t index = 0; index < count; ++index)
            {
                if(const auto err = reader->at(index)) return err;

                std::pair<Key, T> element {};
                if(const auto err = serializer.deserialize(element, std::forward<ArgsT>(args)...))
                    return err;

                if(const auto err = reader->leave()) return err;

                value.emplace(std::move(element.first), std::move(element.second));
            }

            return {};
        }
    };

    template<>
    struct SerializerSpec<glm::vec2> final
    {
        static constexpr ValueType value_type = ValueType::kArray;

        static std::error_code serialize(Serializer& serializer, const glm::vec2& value)
        {
            if(const auto err = serializer.serialize(value.x)) return err;
            return serializer.serialize(value.y);
        }

        static std::error_code deserialize(Serializer& serializer, glm::vec2& value)
        {
            auto* reader = serializer.reader();
            if(reader->kind() != FormatNode::kArray || reader->size() != 2) return Error::kTypeMismatch;

            if(const auto err = reader->at(0)) return err;
            if(const auto err = serializer.deserialize(value.x)) return err;
            if(const auto err = reader->leave()) return err;

            if(const auto err = reader->at(1)) return err;
            if(const auto err = serializer.deserialize(value.y)) return err;
            return reader->leave();
        }
    };

    template<>
    struct SerializerSpec<glm::vec3> final
    {
        static constexpr ValueType value_type = ValueType::kArray;

        static std::error_code serialize(Serializer& serializer, const glm::vec3& value)
        {
            if(const auto err = serializer.serialize(value.x)) return err;
            if(const auto err = serializer.serialize(value.y)) return err;
            return serializer.serialize(value.z);
        }

        static std::error_code deserialize(Serializer& serializer, glm::vec3& value)
        {
            auto* reader = serializer.reader();
            if(reader->kind() != FormatNode::kArray || reader->size() != 3) return Error::kTypeMismatch;

            if(const auto err = reader->at(0)) return err;
            if(const auto err = serializer.deserialize(value.x)) return err;
            if(const auto err = reader->leave()) return err;

            if(const auto err = reader->at(1)) return err;
            if(const auto err = serializer.deserialize(value.y)) return err;
            if(const auto err = reader->leave()) return err;

            if(const auto err = reader->at(2)) return err;
            if(const auto err = serializer.deserialize(value.z)) return err;
            return reader->leave();
        }
    };

    template<>
    struct SerializerSpec<glm::vec4> final
    {
        static constexpr ValueType value_type = ValueType::kArray;

        static std::error_code serialize(Serializer& serializer, const glm::vec4& value)
        {
            if(const auto err = serializer.serialize(value.x)) return err;
            if(const auto err = serializer.serialize(value.y)) return err;
            if(const auto err = serializer.serialize(value.z)) return err;
            return serializer.serialize(value.w);
        }

        static std::error_code deserialize(Serializer& serializer, glm::vec4& value)
        {
            auto* reader = serializer.reader();
            if(reader->kind() != FormatNode::kArray || reader->size() != 4) return Error::kTypeMismatch;

            for(std::size_t index = 0; index < 4; ++index)
            {
                if(const auto err = reader->at(index)) return err;
                if(const auto err = serializer.deserialize(value[static_cast<glm::vec4::length_type>(index)])) return err;
                if(const auto err = reader->leave()) return err;
            }

            return {};
        }
    };

    template<>
    struct SerializerSpec<glm::quat> final
    {
        static constexpr ValueType value_type = ValueType::kArray;

        static std::error_code serialize(Serializer& serializer, const glm::quat& value)
        {
            if(const auto err = serializer.serialize(value.x)) return err;
            if(const auto err = serializer.serialize(value.y)) return err;
            if(const auto err = serializer.serialize(value.z)) return err;
            return serializer.serialize(value.w);
        }

        static std::error_code deserialize(Serializer& serializer, glm::quat& value)
        {
            auto* reader = serializer.reader();
            if(reader->kind() != FormatNode::kArray || reader->size() != 4) return Error::kTypeMismatch;

            if(const auto err = reader->at(0)) return err;
            if(const auto err = serializer.deserialize(value.x)) return err;
            if(const auto err = reader->leave()) return err;

            if(const auto err = reader->at(1)) return err;
            if(const auto err = serializer.deserialize(value.y)) return err;
            if(const auto err = reader->leave()) return err;

            if(const auto err = reader->at(2)) return err;
            if(const auto err = serializer.deserialize(value.z)) return err;
            if(const auto err = reader->leave()) return err;

            if(const auto err = reader->at(3)) return err;
            if(const auto err = serializer.deserialize(value.w)) return err;
            return reader->leave();
        }
    };
}
