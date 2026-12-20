//
// Created by stuka on 20.12.2026.
//

module sgf.scene:allocator;

import std;

namespace sgf::scene::detail
{
    /// Allocator that feeds EnTT from a memory resource.
    /// polymorphic_allocator cannot be used with basic_registry: allocate_shared
    /// reconstructs storage through uses-allocator construction and fails.
    template<typename T>
    struct Allocator
    {
        using value_type = T;

        std::pmr::memory_resource* resource { std::pmr::get_default_resource() };

        Allocator() = default;

        explicit Allocator(std::pmr::memory_resource* resource) noexcept :
            resource(resource ? resource : std::pmr::get_default_resource())
        { }

        template<typename U>
        Allocator(const Allocator<U>& other) noexcept :
            resource(other.resource)
        { }

        [[nodiscard]] T* allocate(std::size_t count)
        {
            return static_cast<T*>(resource->allocate(count * sizeof(T), alignof(T)));
        }

        void deallocate(T* pointer, std::size_t count) noexcept
        {
            resource->deallocate(pointer, count * sizeof(T), alignof(T));
        }

        template<typename U>
        [[nodiscard]] bool operator==(const Allocator<U>& other) const noexcept
        {
            return resource == other.resource;
        }
    };
}
