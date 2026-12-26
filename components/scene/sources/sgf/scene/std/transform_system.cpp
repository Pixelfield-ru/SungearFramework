//
// Created by stuka on 20.12.2026.
//

module;
#include <glm/geometric.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/matrix.hpp>
#include <glm/mat3x3.hpp>
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>
#include "sgf/core/math/constants.h"

module sgf.scene;

import std;
import sgf.core;
import sgf.runtime;
import :active;
import :entity;
import :hierarchy;
import :scene;
import :transform;

namespace sgf::scene
{
    namespace
    {
        void updateAxes(Transform& transform)
        {
            transform.right = transform.rotation * core::kRight3;
            transform.up = transform.rotation * core::kUp3;
            transform.forward = transform.rotation * core::kForward3;
        }

        void normalizeRotation(Transform& transform)
        {
            if(glm::dot(transform.rotation, transform.rotation) > core::kEpsilon)
            {
                transform.rotation = glm::normalize(transform.rotation);
            }
            else
            {
                transform.rotation = glm::quat { 1.0f, 0.0f, 0.0f, 0.0f };
            }
        }

        void updateLocal(Transform& transform)
        {
            normalizeRotation(transform);

            transform.model = glm::translate(glm::mat4(1.0f), transform.position) *
                glm::mat4_cast(transform.rotation) *
                glm::scale(glm::mat4(1.0f), transform.scale);

            updateAxes(transform);
        }

        void decomposeWorld(Transform& transform)
        {
            transform.position = glm::vec3(transform.model[3]);

            auto axis_x = glm::vec3(transform.model[0]);
            auto axis_y = glm::vec3(transform.model[1]);
            auto axis_z = glm::vec3(transform.model[2]);

            transform.scale = {
                glm::length(axis_x),
                glm::length(axis_y),
                glm::length(axis_z)
            };

            if(transform.scale.x > core::kEpsilon) axis_x /= transform.scale.x;
            if(transform.scale.y > core::kEpsilon) axis_y /= transform.scale.y;
            if(transform.scale.z > core::kEpsilon) axis_z /= transform.scale.z;

            glm::mat3 rotation_matrix { axis_x, axis_y, axis_z };
            if(glm::determinant(rotation_matrix) < 0.0f)
            {
                transform.scale.x = -transform.scale.x;
                rotation_matrix[0] = -rotation_matrix[0];
            }

            transform.rotation = glm::quat_cast(rotation_matrix);
            normalizeRotation(transform);
            updateAxes(transform);
        }

        [[nodiscard]] Entity parentWithTransform(const Scene& scene, Entity entity)
        {
            const auto* link = scene.tryGet<Parent>(entity);
            if(!link || link->parent == kNullEntity) return kNullEntity;
            if(!scene.has<TransformComponent>(link->parent)) return kNullEntity;

            return link->parent;
        }

        void computeWorld(Scene& scene,
                          Entity entity,
                          core::UnorderedSet<Entity>& computed,
                          core::Vector<Entity>& chain)
        {
            if(computed.contains(entity)) return;

            chain.clear();

            // collect all parents
            auto current = entity;
            while(current != kNullEntity && !computed.contains(current))
            {
                chain.push_back(current);
                current = parentWithTransform(scene, current);
            }

            // calculate the child (entity) transform from top parent to the child
            for(auto i = chain.size(); i-- > 0;)
            {
                const auto node = chain[i];
                auto& transform = scene.get<TransformComponent>(node);
                const auto parent = parentWithTransform(scene, node);

                if(parent != kNullEntity && computed.contains(parent))
                {
                    const auto& parent_world = scene.get<TransformComponent>(parent).world;
                    transform.world.model = parent_world.model * transform.local.model;
                    decomposeWorld(transform.world);
                }
                else
                {
                    transform.world = transform.local;
                }

                computed.insert(node);
            }
        }
    }

    std::span<const std::uint32_t> TransformSystem::reads() const noexcept
    {
        return read_ids_;
    }

    std::span<const std::uint32_t> TransformSystem::writes() const noexcept
    {
        return write_ids_;
    }

    std::error_code TransformSystem::initialize(runtime::SystemContext& context)
    {
        if(!context.resources.hasType<Scenes>())
        {
            context.resources.emplace<Scenes>(context.get_allocator());
        }

        if(!context.resources.hasType<TransformReady>())
        {
            context.resources.emplace<TransformReady>();
        }

        return {};
    }

    std::error_code TransformSystem::execute(runtime::SystemContext& context)
    {
        context.resources.write<Scenes>().eachActive([](Scene& scene) {
            update(scene);
        });

        return {};
    }

    void TransformSystem::update(Scene& scene)
    {
        const auto alloc = scene.get_allocator();

        core::Vector<Entity> entities { alloc };
        scene.each<TransformComponent>(Exclude<DisabledInHierarchy> {}, [&](Entity entity, TransformComponent& transform) {
            updateLocal(transform.local);
            entities.push_back(entity);
        });

        core::UnorderedSet<Entity> computed { alloc };
        core::Vector<Entity> chain { alloc };

        for(const auto entity : entities)
        {
            computeWorld(scene, entity, computed, chain);
        }
    }
}
