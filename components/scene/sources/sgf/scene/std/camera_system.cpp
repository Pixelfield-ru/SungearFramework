//
// Created by stuka on 21.12.2026.
//

module;
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/mat4x4.hpp>
#include <glm/trigonometric.hpp>
#include <glm/vec3.hpp>

module sgf.scene;

import std;
import sgf.core;
import sgf.runtime;
import :active;
import :camera;
import :scene;
import :transform;

namespace sgf::scene
{
    namespace
    {
        [[nodiscard]] glm::mat4 makeView(const Transform& world)
        {
            return glm::lookAtRH(world.position, world.position + world.forward, world.up);
        }

        [[nodiscard]] glm::mat4 makeProjection(const CameraComponent& camera, float aspect)
        {
            if(camera.projection == Projection::kOrthographic)
            {
                const auto half_height = camera.ortho_height * 0.5f;
                const auto half_width = half_height * aspect;

                return glm::orthoRH_ZO(
                    -half_width,
                    half_width,
                    -half_height,
                    half_height,
                    camera.near_plane,
                    camera.far_plane);
            }

            return glm::perspectiveRH_ZO(
                glm::radians(camera.fov),
                aspect,
                camera.near_plane,
                camera.far_plane);
        }
    }

    std::span<const std::uint32_t> CameraSystem::reads() const noexcept
    {
        return read_ids_;
    }

    std::span<const std::uint32_t> CameraSystem::writes() const noexcept
    {
        return write_ids_;
    }

    std::error_code CameraSystem::initialize(runtime::SystemContext& context)
    {
        if(!context.resources.hasType<Scenes>())
        {
            context.resources.emplace<Scenes>(context.get_allocator());
        }

        if(!context.resources.hasType<Viewport>())
        {
            context.resources.emplace<Viewport>();
        }

        if(!context.resources.hasType<CameraReady>())
        {
            context.resources.emplace<CameraReady>();
        }

        return {};
    }

    std::error_code CameraSystem::execute(runtime::SystemContext& context)
    {
        const auto& viewport = context.resources.read<Viewport>();
        context.resources.write<Scenes>().eachActive([&](Scene& scene) {
            update(scene, viewport);
        });

        return {};
    }

    void CameraSystem::update(Scene& scene, const Viewport& viewport)
    {
        const auto aspect = viewport.aspect();

        scene.each<CameraComponent, TransformComponent>(
            Exclude<DisabledInHierarchy> {},
            [&](CameraComponent& camera, TransformComponent& transform) {
                camera.view = makeView(transform.world);
                camera.projection_matrix = makeProjection(camera, aspect);
                camera.view_projection = camera.projection_matrix * camera.view;
            });
    }
}
