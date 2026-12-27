//
// Created by stuka on 21.10.2026.
//

module;
#include "sgf/core/utility/assert.h"

export module sgf.core:memory;

import std;
import :utility.assert;

export namespace sgf::core
{
    inline constexpr std::uint32_t stack_optimal_size = 2048;

    template<typename T>
    struct MemoryResourceDeleter
    {
        std::pmr::memory_resource* resource { };
        void* object { };

        void (*destroy)(std::pmr::memory_resource*, void*) { };

        MemoryResourceDeleter() = default;

        MemoryResourceDeleter(std::pmr::memory_resource* resource, T* object) : resource { resource },
            object { object },
            destroy { &destroyAs<T> }
        {
        }

        template<typename U>
        requires std::convertible_to<U*, T*>
        MemoryResourceDeleter(const MemoryResourceDeleter<U>& other) noexcept : resource { other.resource },
            object { other.object },
            destroy { other.destroy }
        {
        }

        void operator()(T*) const { destroy(resource, object); }

        template<typename U>
        static void destroyAs(std::pmr::memory_resource* resource, void* object)
        {
            std::pmr::polymorphic_allocator<U> { resource }.delete_object(static_cast<U*>(object));
        }
    };

    template<typename T>
    using UniquePtr = std::unique_ptr<T, MemoryResourceDeleter<T>>;

    template<typename T, typename... Args>
    UniquePtr<T> makeUnique(std::pmr::polymorphic_allocator<T> allocator, Args&&... args)
    {
        T *const object = allocator.template new_object<T>(std::forward<Args>(args)...);

        return UniquePtr<T> {
            object,
            MemoryResourceDeleter<T> { allocator.resource(), object }
        };
    }

    template<typename T>
    using SharedPtr = std::shared_ptr<T>;

    template<typename T, typename... Args>
    SharedPtr<T> makeShared(std::pmr::polymorphic_allocator<T> allocator, Args&&... args)
    {
        return std::allocate_shared<T>(allocator, std::forward<Args>(args)...);
    }

    template<typename T>
    using Vector = std::pmr::vector<T>;

    template<typename T>
    using List = std::pmr::list<T>;

    template<typename T>
    using Deque = std::pmr::deque<T>;

    template<typename T, typename ContainerT = Deque<T>>
    using Queue = std::queue<T, ContainerT>;

    template<typename T, typename Hasher = std::hash<T>, class Eq = std::equal_to<T>>
    using UnorderedSet = std::pmr::unordered_set<T, Hasher, Eq>;

    template <typename KeyT, typename ValueT, typename Hasher = std::hash<KeyT>, typename KeyEq = std::equal_to<KeyT>>
    using UnorderedMap = std::pmr::unordered_map<KeyT, ValueT, Hasher, KeyEq>;

    template<typename CharT>
    using BasicString = std::pmr::basic_string<CharT>;
    using String = std::pmr::string;
    using U32String = std::pmr::basic_string<char32_t>;

    template<typename Signature>
    class Function;

    /// Move-only callable stored through a pmr allocator.
    template<typename R, typename... Args>
    class Function<R(Args...)> final
    {
    public:
        using allocator_type = std::pmr::polymorphic_allocator<>;

        Function() = default;
        explicit Function(const allocator_type& alloc) :
            resource_(alloc.resource())
        { }
        Function(std::allocator_arg_t, const allocator_type& alloc) :
            Function(alloc)
        { }
        template<typename Alloc>
        Function(std::allocator_arg_t, const Alloc& alloc) :
            resource_(alloc.resource())
        { }

        template<typename Fn>
        requires (!std::same_as<std::decay_t<Fn>, Function>)
        Function(Fn&& fn, const allocator_type& alloc = {})
        {
            store(std::forward<Fn>(fn), alloc);
        }

        Function(const Function&) = delete;
        Function(Function&& other) noexcept :
            object_(std::exchange(other.object_, nullptr)),
            resource_(other.resource_),
            invoke_(other.invoke_),
            destroy_(other.destroy_)
        { }
        template<typename Alloc>
        Function(std::allocator_arg_t, const Alloc&, Function&& other) :
            Function(std::move(other))
        { }
        template<typename Alloc>
        Function(Function&& other, const Alloc&) :
            Function(std::move(other))
        { }

        ~Function()
        {
            reset();
        }

        Function& operator=(const Function&) = delete;
        Function& operator=(Function&& other) noexcept
        {
            if(this == std::addressof(other)) return *this;

            reset();
            object_ = std::exchange(other.object_, nullptr);
            resource_ = other.resource_;
            invoke_ = other.invoke_;
            destroy_ = other.destroy_;
            return *this;
        }

        [[nodiscard]] explicit operator bool() const noexcept
        {
            return object_ != nullptr;
        }

        [[nodiscard]] allocator_type get_allocator() const noexcept
        {
            return allocator_type { resource_ };
        }

        R operator()(Args... args) const
        {
            SGF_ASSERT(object_ != nullptr, "Function is empty");
            return invoke_(object_, std::forward<Args>(args)...);
        }

    private:
        template<typename Fn>
        void store(Fn&& fn, const allocator_type& alloc)
        {
            using Stored = std::decay_t<Fn>;
            static_assert(std::is_invocable_r_v<R, Stored&, Args...>, "callable does not match Function signature");

            resource_ = alloc.resource() ? alloc.resource() : std::pmr::get_default_resource();
            std::pmr::polymorphic_allocator<Stored> allocator { resource_ };
            object_ = allocator.template new_object<Stored>(std::forward<Fn>(fn));
            invoke_ = &invokeStored<Stored>;
            destroy_ = &destroyStored<Stored>;
        }

        void reset() noexcept
        {
            if(object_ && destroy_) destroy_(object_, resource_);

            object_ = nullptr;
            invoke_ = nullptr;
            destroy_ = nullptr;
        }

        template<typename Stored>
        static R invokeStored(void* object, Args... args)
        {
            return (*static_cast<Stored*>(object))(std::forward<Args>(args)...);
        }

        template<typename Stored>
        static void destroyStored(void* object, std::pmr::memory_resource* resource)
        {
            std::pmr::polymorphic_allocator<Stored> { resource }.delete_object(static_cast<Stored*>(object));
        }

        void* object_ {};
        std::pmr::memory_resource* resource_ {};
        R (*invoke_)(void*, Args...) {};
        void (*destroy_)(void*, std::pmr::memory_resource*) {};
    };
}
