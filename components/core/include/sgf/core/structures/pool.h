//
// Created by stuka on 02.12.2026.
//

#pragma once

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <utility>

#include "sgf/core/memory.h"
#include "sgf/core/utility/assert.h"

namespace sgf::core
{
    /// Match that accepts any free object.
    struct FirstFree
    {
        template<typename T>
        constexpr bool operator()(const T&) const noexcept
        {
            return true;
        }
    };

    /// Single-threaded pool of reusable objects.
    /// add and emplace return the object checked out.
    /// acquire returns the first free object for which match returns true, or nullptr.
    /// release returns a checked-out object to the free list.
    template<typename T>
    struct Pool final
    {
        using allocator_type = std::pmr::polymorphic_allocator<>;

        Pool(const allocator_type& alloc = {}) noexcept :
            objects_(alloc),
            free_(alloc)
        { }
        Pool(const Pool&) = delete;
        Pool(const Pool&, const allocator_type&) = delete;
        Pool(Pool&&) = default;
        Pool(Pool&& other, const allocator_type& alloc) :
            objects_(std::move(other.objects_), alloc),
            free_(std::move(other.free_), alloc)
        { }

        /// Stores an object and returns it checked out.
        [[nodiscard]] T& add(T&& object)
        {
            free_.reserve(free_.size() + 1);
            objects_.push_back(std::move(object));
            free_.push_back(0);
            return objects_.back();
        }

        /// Constructs an object in the pool and returns it checked out.
        template<typename... Args>
        [[nodiscard]] T& emplace(Args&&... args)
        {
            free_.reserve(free_.size() + 1);
            objects_.emplace_back(std::forward<Args>(args)...);
            free_.push_back(0);
            return objects_.back();
        }

        /// First free object for which match returns true, or nullptr.
        template<typename Match = FirstFree>
        requires std::predicate<Match&, const T&>
        [[nodiscard]] T* acquire(Match match = {})
        {
            for(std::size_t i = 0; i < objects_.size(); ++i)
            {
                if(!free_[i]) continue;
                if(!std::invoke(match, static_cast<const T&>(objects_[i]))) continue;

                free_[i] = 0;
                return std::addressof(objects_[i]);
            }

            return nullptr;
        }

        void release(T& object)
        {
            release(std::addressof(object));
        }

        void release(T* object)
        {
            SGF_ASSERT(object, "Object is null");

            for(std::size_t i = 0; i < objects_.size(); ++i)
            {
                if(std::addressof(objects_[i]) != object) continue;

                SGF_ASSERT(!free_[i], "Object is already free");
                free_[i] = 1;
                return;
            }

            SGF_ASSERT(false, "Object is not in the pool");
        }

        [[nodiscard]] std::size_t size() const noexcept
        {
            return objects_.size();
        }

        [[nodiscard]] allocator_type get_allocator() const noexcept
        {
            return objects_.get_allocator();
        }

        Pool& operator=(const Pool&) = delete;

        Pool& operator=(Pool&& other) noexcept
        {
            if(std::addressof(other) == this) return *this;

            objects_ = std::move(other.objects_);
            free_ = std::move(other.free_);

            return *this;
        }

    private:
        Deque<T> objects_;
        /// 0 is checked out, 1 is free. Same order as objects_.
        Vector<std::uint8_t> free_;
    };
}
