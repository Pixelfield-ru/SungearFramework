//
// Created by stuka on 20.12.2026.
//

export module sgf.scene:name;

import std;
import sgf.core;

export namespace sgf::scene
{
    struct Name final
    {
        using allocator_type = std::pmr::polymorphic_allocator<>;

        core::String name;

        explicit Name(const allocator_type& alloc = {}) :
            name(alloc)
        { }
        explicit Name(std::string_view text, const allocator_type& alloc = {}) :
            name(text, alloc)
        { }
        Name(const Name&) = default;
        Name(const Name& other, const allocator_type& alloc) :
            name(other.name, alloc)
        { }
        Name(Name&&) noexcept = default;
        Name(Name&& other, const allocator_type& alloc) :
            name(std::move(other.name), alloc)
        { }

        [[nodiscard]] allocator_type get_allocator() const noexcept
        {
            return name.get_allocator();
        }

        Name& operator=(const Name&) = default;
        Name& operator=(Name&&) noexcept = default;
    };
}
