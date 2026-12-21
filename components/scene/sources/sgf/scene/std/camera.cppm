//
// Created by stuka on 21.12.2026.
//

module;
#include <glm/mat4x4.hpp>

export module sgf.scene:camera;

import std;

export namespace sgf::scene
{
    enum class Projection : std::uint8_t
    {
        kPerspective,
        kOrthographic
    };

    /// Projection parameters of a camera entity.
    /// Pose comes from TransformComponent. Aspect comes from the viewport.
    struct CameraComponent final
    {
        Projection projection = Projection::kPerspective;
        /// Vertical field of view in degrees. Used by perspective projection.
        float fov = 75.0f;
        float near_plane = 0.05f;
        float far_plane = 500.0f;
        /// Full vertical size in world units. Used by orthographic projection.
        float ortho_height = 10.0f;
        bool active = true;

        glm::mat4 view { 1.0f };
        glm::mat4 projection_matrix { 1.0f };
        glm::mat4 view_projection { 1.0f };
    };

    /// Viewport size used to build camera aspect. Written by the application.
    struct Viewport final
    {
        std::uint32_t width = 1;
        std::uint32_t height = 1;

        [[nodiscard]] float aspect() const noexcept
        {
            if(height == 0) return 1.0f;
            return static_cast<float>(width) / static_cast<float>(height);
        }
    };

    /// Produced by CameraSystem after camera matrices are valid.
    struct CameraReady final { };
}
