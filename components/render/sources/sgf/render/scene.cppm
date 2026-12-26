//
// Created by stuka on 29.11.2026.
//

module;
#include <glm/mat4x4.hpp>

export module sgf.render:scene;

import std;
import sgf.rhi;
import sgf.shading;
import sgf.core;

// todo: review & refactor
export namespace sgf::render
{
    /// Index of Item::material when the item has no material.
    inline constexpr std::uint32_t kInvalidIndex = ~std::uint32_t{0};

    /// Field of a material parameter block. A material field is its own derived type.
    /// Alignment defaults to alignof(T) and must be a power of two at least that large.
    template<typename T, std::size_t Alignment = alignof(T)>
    struct Parameter
    {
        static_assert(std::has_single_bit(Alignment) && Alignment >= alignof(T),
                      "parameter alignment must be a power of two and at least alignof(T)");

        using value_type = T;
        static constexpr std::size_t alignment = Alignment;
    };

    struct BaseColor : Parameter<glm::vec4> {};
    struct Metallic : Parameter<float> {};
    struct Roughness : Parameter<float> {};

    /// Id is a distinct type derived from Parameter. Its value_type is the stored bytes.
    template<typename Id>
    concept MaterialParameterId =
        requires
        {
            typename Id::value_type;
            { Id::alignment } -> std::convertible_to<std::size_t>;
        } &&
        std::derived_from<Id, Parameter<typename Id::value_type, Id::alignment>> &&
        std::is_trivially_copyable_v<typename Id::value_type> &&
        !std::is_pointer_v<typename Id::value_type>;

    /// Field order of a material. The order is the shader block order.
    template<MaterialParameterId... Ids>
    struct ParameterList
    {
    private:
        template<typename T, typename... Rest>
        static consteval std::size_t count()
        {
            return (std::size_t{std::is_same_v<T, Rest>} + ... + 0);
        }

        static_assert(((count<Ids, Ids...>() == 1) && ...), "material parameter appears twice");
    };

    struct MaterialParameter final
    {
        std::uint32_t id {};
        std::uint32_t offset {};
        std::uint32_t size {};
    };

    struct MaterialTexture final
    {
        const rhi::IImageView* view {};
        const rhi::ISampler* sampler {};
    };

    struct Material final
    {
        using allocator_type = std::pmr::polymorphic_allocator<>;

        std::uint32_t version {};
        std::array<MaterialTexture, shading::texture_slot_count> textures {};
        shading::AlphaMode alpha = shading::AlphaMode::kOpaque;
        bool double_sided = false;

        explicit Material(const allocator_type& alloc = {}) :
            parameters_data_(alloc),
            parameters_(alloc)
        { }

        /// Allocates the parameter block and builds its layout. Bytes start at zero.
        /// Ids are the shader block order. setParameter does not add fields after this.
        template<MaterialParameterId... Ids>
        explicit Material(ParameterList<Ids...>, const allocator_type& alloc = {}) :
            parameters_data_(alloc),
            parameters_(alloc)
        {
            parameters_.reserve(sizeof...(Ids));
            std::size_t cursor = 0;
            const bool laid_out = (appendParameter<Ids>(cursor) && ...);
            if(!laid_out)
            {
                parameters_.clear();
                return;
            }
            parameters_data_.resize(cursor, std::byte{0});
        }
        Material(const Material&) = default;
        Material(const Material& other, const allocator_type& alloc) :
            version(other.version),
            parameters_data_(other.parameters_data_, alloc),
            parameters_(other.parameters_, alloc),
            textures(other.textures),
            alpha(other.alpha),
            double_sided(other.double_sided)
        { }
        Material(Material&&) = default;
        Material(Material&& other, const allocator_type& alloc) noexcept :
            version(other.version),
            parameters_data_(std::move(other.parameters_data_), alloc),
            parameters_(std::move(other.parameters_), alloc),
            textures(std::move(other.textures)),
            alpha(other.alpha),
            double_sided(other.double_sided)
        { }

        /// Overwrites a field declared by the layout and bumps `version`.
        /// Returns kInvalidArgument when the field is not in the layout.
        template<MaterialParameterId Id>
        [[nodiscard]] std::error_code setParameter(const typename Id::value_type& value)
        {
            return writeParameter(core::typeIndex<Id>(), value);
        }

        /// Stored field, or empty when this field is not in the layout.
        template<MaterialParameterId Id>
        [[nodiscard]] std::optional<typename Id::value_type> parameter() const
        {
            return readParameter<typename Id::value_type>(core::typeIndex<Id>());
        }

        /// Bytes of the parameter block, including alignment padding.
        [[nodiscard]] const core::Vector<std::byte>& parametersData() const noexcept
        {
            return parameters_data_;
        }

        [[nodiscard]] allocator_type get_allocator() const noexcept
        {
            return parameters_data_.get_allocator();
        }

        Material& operator=(const Material&) = default;
        Material& operator=(Material&&) noexcept = default;

    private:
        template<MaterialParameterId Id>
        [[nodiscard]] bool appendParameter(std::size_t& cursor)
        {
            constexpr auto size = sizeof(typename Id::value_type);
            constexpr auto alignment = Id::alignment;
            const auto offset = (cursor + alignment - 1) & ~(alignment - 1);
            const auto end = offset + size;
            if(end > std::numeric_limits<std::uint32_t>::max()) return false;

            parameters_.push_back(MaterialParameter {
                core::typeIndex<Id>(),
                static_cast<std::uint32_t>(offset),
                static_cast<std::uint32_t>(size)
            });
            cursor = end;
            return true;
        }

        template<typename T>
        requires (std::is_trivially_copyable_v<T> && !std::is_pointer_v<T>)
        [[nodiscard]] std::error_code writeParameter(std::uint32_t id, const T& value)
        {
            const auto size = sizeof(T);

            for(const auto& parameter : parameters_)
            {
                if(parameter.id != id) continue;
                if(parameter.size != size) return core::Error::kInvalidArgument;

                std::memcpy(parameters_data_.data() + parameter.offset, std::addressof(value), size);
                ++version;
                return {};
            }

            return core::Error::kInvalidArgument;
        }

        template<typename T>
        requires (std::is_trivially_copyable_v<T> && !std::is_pointer_v<T>)
        [[nodiscard]] std::optional<T> readParameter(std::uint32_t id) const
        {
            for(const auto& parameter : parameters_)
            {
                if(parameter.id != id) continue;
                if(parameter.size != sizeof(T)) return std::nullopt;

                std::array<std::byte, sizeof(T)> bytes {};
                std::memcpy(bytes.data(), parameters_data_.data() + parameter.offset, sizeof(T));
                return std::bit_cast<T>(bytes);
            }

            return std::nullopt;
        }

        core::Vector<std::byte> parameters_data_;
        core::Vector<MaterialParameter> parameters_;
    };

    struct Item final
    {
        const rhi::IBuffer* vertices {};
        const rhi::IBuffer* indices {};
        std::uint32_t index_count {};
        rhi::IndexType index_type = rhi::IndexType::kUint32;

        glm::mat4 world = glm::mat4(1.0f);
        const rhi::IBuffer* instances {};
        std::uint32_t instance_count = 1;

        std::uint32_t material = kInvalidIndex;
    };


    struct Camera final
    {
        glm::mat4 view { 1.0f };
        glm::mat4 projection { 1.0f };
        glm::mat4 view_projection { 1.0f };
        glm::mat4 world { 1.0f };
    };

    struct Scene final
    {
        using allocator_type = std::pmr::polymorphic_allocator<>;

        core::Vector<Material> materials;
        core::Vector<Item> items;

        explicit Scene(const allocator_type& alloc = {}) :
            materials(alloc),
            items(alloc)
        { }
        Scene(std::allocator_arg_t, const allocator_type& alloc) :
            Scene(alloc)
        { }
        Scene(const Scene&) = default;
        Scene(const Scene& other, const allocator_type& alloc) :
            materials(other.materials, alloc),
            items(other.items, alloc)
        { }
        Scene(Scene&&) noexcept = default;
        Scene(Scene&& other, const allocator_type& alloc) noexcept :
            materials(std::move(other.materials), alloc),
            items(std::move(other.items), alloc)
        { }

        [[nodiscard]] allocator_type get_allocator() const noexcept
        {
            return materials.get_allocator();
        }

        Scene& operator=(const Scene&) = default;
        Scene& operator=(Scene&&) noexcept = default;
    };

    /// Render scenes ready for drawing.
    struct RenderSceneReady final
    {
        using allocator_type = std::pmr::polymorphic_allocator<>;

        struct Slot final
        {
            using allocator_type = std::pmr::polymorphic_allocator<>;

            core::UniquePtr<Scene> scene;
            core::Vector<Camera> cameras;

            explicit Slot(const allocator_type& alloc = {}) :
                cameras(alloc)
            { }
            Slot(std::allocator_arg_t, const allocator_type& alloc) :
                Slot(alloc)
            { }
            Slot(const Slot&) = delete;
            Slot(Slot&&) noexcept = default;
            Slot(Slot&& other, const allocator_type& alloc) :
                scene(std::move(other.scene)),
                cameras(std::move(other.cameras), alloc)
            { }
            Slot(std::allocator_arg_t, const allocator_type& alloc, Slot&& other) :
                Slot(std::move(other), alloc)
            { }

            [[nodiscard]] allocator_type get_allocator() const noexcept
            {
                return cameras.get_allocator();
            }

            Slot& operator=(const Slot&) = delete;
            Slot& operator=(Slot&&) noexcept = default;
        };

        core::Vector<Slot> scenes;

        explicit RenderSceneReady(const allocator_type& alloc = {}) :
            scenes(alloc)
        { }
        RenderSceneReady(const RenderSceneReady&) = delete;
        RenderSceneReady(RenderSceneReady&&) noexcept = default;
        RenderSceneReady(RenderSceneReady&& other, const allocator_type& alloc) :
            scenes(std::move(other.scenes), alloc)
        { }

        RenderSceneReady& operator=(const RenderSceneReady&) = delete;
        RenderSceneReady& operator=(RenderSceneReady&&) noexcept = default;
    };
}
