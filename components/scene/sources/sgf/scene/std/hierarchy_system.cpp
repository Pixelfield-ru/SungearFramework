//
// Created by stuka on 20.12.2026.
//

module;
#include "sgf/core/utility/assert.h"

module sgf.scene;

import std;
import sgf.core;
import sgf.runtime;
import :active;
import :entity;
import :hierarchy;
import :scene;

namespace sgf::scene
{
    namespace
    {
        void removeChild(Scene& scene, Entity parent, Entity child)
        {
            auto* children = scene.tryGet<Children>(parent);
            if(!children) return;

            auto& list = children->children;
            const auto it = std::ranges::find(list, child);
            if(it == list.end()) return;

            list.erase(it);
        }

        void addChild(Scene& scene, Entity parent, Entity child)
        {
            if(!scene.has<Children>(parent))
            {
                scene.emplace<Children>(parent);
            }

            auto& list = scene.get<Children>(parent).children;
            if(std::ranges::find(list, child) != list.end()) return;

            list.push_back(child);
        }

        [[nodiscard]] bool createsCycle(const Scene& scene, Entity child, Entity parent)
        {
            auto current = parent;
            while(current != kNullEntity && scene.alive(current))
            {
                if(current == child) return true;

                const auto* link = scene.tryGet<Parent>(current);
                if(!link) break;

                current = link->parent;
            }

            return false;
        }

        void collectDescendants(Scene& scene, Entity entity, core::Vector<Entity>& out)
        {
            core::Vector<Entity> stack { scene.get_allocator() };
            stack.push_back(entity);

            while(!stack.empty())
            {
                const auto current = stack.back();
                stack.pop_back();

                scene.each<Parent>([&](Entity child, Parent& parent) {
                    if(parent.parent != current) return;
                    if(!scene.alive(child)) return;

                    out.push_back(child);
                    stack.push_back(child);
                });
            }
        }
    }

    std::span<const std::uint32_t> HierarchySystem::reads() const noexcept
    {
        return read_ids_;
    }

    std::span<const std::uint32_t> HierarchySystem::writes() const noexcept
    {
        return write_ids_;
    }

    void repairHierarchy(Scene& scene)
    {
        const auto alloc = scene.get_allocator();

        core::Vector<Entity> parents { alloc };
        scene.each<Parent>([&](Entity entity, Parent&) {
            parents.push_back(entity);
        });

        for(const auto entity : parents)
        {
            const auto parent = scene.get<Parent>(entity).parent;
            // if the parent is invalid then clear the parent
            if(parent == kNullEntity ||
               !scene.alive(parent) ||
               parent == entity ||
               createsCycle(scene, entity, parent))
            {
                HierarchySystem::clearParent(scene, entity);
            }
        }

        // clear old children
        scene.each<Children>([&](Children& children) {
            children.children.clear();
        });

        // collect actual parents
        parents.clear();
        scene.each<Parent>([&](Entity entity, Parent&) {
            parents.push_back(entity);
        });

        // add children to every entity
        for(const auto entity : parents)
        {
            const auto parent = scene.get<Parent>(entity).parent;
            if(parent == kNullEntity || !scene.alive(parent)) continue;

            // add current entity as child into the parent
            addChild(scene, parent, entity);
        }

        scene.updateActiveInHierarchy();
    }

    std::error_code HierarchySystem::initialize(runtime::SystemContext& context)
    {
        if(!context.resources.hasType<Scenes>())
        {
            context.resources.emplace<Scenes>(context.get_allocator());
        }

        if(!context.resources.hasType<HierarchyReady>())
        {
            context.resources.emplace<HierarchyReady>();
        }

        return {};
    }

    std::error_code HierarchySystem::execute(runtime::SystemContext& context)
    {
        context.resources.write<Scenes>().eachActive([](Scene& scene) {
            repairHierarchy(scene);
        });

        return {};
    }

    std::error_code HierarchySystem::setParent(Scene& scene, Entity child, Entity parent)
    {
        if(!scene.alive(child)) return core::Error::kInvalidArgument;
        if(child == parent) return core::Error::kInvalidArgument;

        if(parent == kNullEntity)
        {
            clearParent(scene, child);
            return {};
        }

        if(!scene.alive(parent)) return core::Error::kInvalidArgument;
        if(createsCycle(scene, child, parent)) return core::Error::kInvalidArgument;

        // if parent does not have 'child' in the children list
        if(scene.has<Parent>(child) && scene.get<Parent>(child).parent == parent)
        {
            addChild(scene, parent, child);
            return {};
        }

        // clear old parent
        clearParent(scene, child);

        if(scene.has<Parent>(child))
        {
            scene.get<Parent>(child).parent = parent;
        }
        else
        {
            scene.emplace<Parent>(child, Parent { parent });
        }

        // add child into the parent
        addChild(scene, parent, child);
        scene.updateActiveInHierarchy();
        return {};
    }

    void HierarchySystem::clearParent(Scene& scene, Entity child)
    {
        if(!scene.alive(child) || !scene.has<Parent>(child)) return;

        const auto parent = scene.get<Parent>(child).parent;
        scene.remove<Parent>(child);

        if(parent != kNullEntity && scene.alive(parent))
        {
            removeChild(scene, parent, child);
        }

        scene.updateActiveInHierarchy();
    }

    void HierarchySystem::destroyHierarchy(Scene& scene, Entity entity)
    {
        SGF_ASSERT(scene.alive(entity), "Entity is not alive");

        core::Vector<Entity> descendants { scene.get_allocator() };
        collectDescendants(scene, entity, descendants);

        clearParent(scene, entity);

        for(const auto descendant : descendants)
        {
            if(!scene.alive(descendant)) continue;
            scene.destroy(descendant);
        }

        scene.destroy(entity);
    }
}
