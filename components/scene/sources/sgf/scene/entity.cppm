//
// Created by stuka on 20.12.2026.
//

module;
#include <entt/entity/entity.hpp>

export module sgf.scene:entity;

import std;

export namespace sgf::scene
{
    /// Entity identifier. Packed index and generation from EnTT.
    using Entity = entt::entity;

    inline constexpr Entity kNullEntity = entt::null;

    [[nodiscard]] constexpr std::uint32_t index(Entity entity) noexcept
    {
        return static_cast<std::uint32_t>(entt::to_entity(entity));
    }

    [[nodiscard]] constexpr std::uint32_t generation(Entity entity) noexcept
    {
        return static_cast<std::uint32_t>(entt::to_version(entity));
    }

    template<typename T>
    concept Component = std::is_object_v<T> &&
        std::same_as<T, std::remove_cv_t<T>> &&
        !std::is_pointer_v<T>;
}
