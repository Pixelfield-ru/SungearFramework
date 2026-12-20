//
// Created by stuka on 20.12.2026.
//

export module sgf.scene:hierarchy;

import std;
import sgf.core;
import :entity;

export namespace sgf::scene
{
    /// Produced by a hierarchy system after Parent/Children are valid.
    struct HierarchyReady final { };

    struct Parent final
    {
        Entity parent { kNullEntity };
    };

    struct Children final
    {
        using allocator_type = std::pmr::polymorphic_allocator<>;

        core::Vector<Entity> children;

        explicit Children(const allocator_type& alloc = {}) :
            children(alloc)
        { }
        Children(const Children&) = default;
        Children(const Children& other, const allocator_type& alloc) :
            children(other.children, alloc)
        { }
        Children(Children&&) noexcept = default;
        Children(Children&& other, const allocator_type& alloc) :
            children(std::move(other.children), alloc)
        { }

        [[nodiscard]] allocator_type get_allocator() const noexcept
        {
            return children.get_allocator();
        }

        Children& operator=(const Children&) = default;
        Children& operator=(Children&&) noexcept = default;
    };
}
