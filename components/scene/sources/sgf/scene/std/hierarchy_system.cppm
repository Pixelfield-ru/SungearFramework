//
// Created by stuka on 20.12.2026.
//

export module sgf.scene:system.hierarchy_system;

import std;
import sgf.core;
import sgf.runtime;
import :entity;
import :hierarchy;
import :scene;

export namespace sgf::scene
{
    /// Keeps Parent and Children in sync and repairs broken hierarchy links.
    struct HierarchySystem final : runtime::ISystem
    {
        HierarchySystem()
        {
            execution_domain_ = core::ExecutionDomain::kCurrent;
            schedule_ = runtime::SystemScheduleType::kFrame;
        }

        [[nodiscard]] std::span<const std::uint32_t> reads() const noexcept override;
        [[nodiscard]] std::span<const std::uint32_t> writes() const noexcept override;

        std::error_code execute(runtime::SystemContext& context) override;
        std::error_code initialize(runtime::SystemContext& context) override;

        /// Attaches child to parent. A null parent detaches the child.
        [[nodiscard]] static std::error_code setParent(Scene& scene, Entity child, Entity parent);

        /// Detaches child from its parent.
        static void clearParent(Scene& scene, Entity child);

        /// Destroys entity and every descendant.
        static void destroyHierarchy(Scene& scene, Entity entity);

    private:
        static inline std::array read_ids_ { core::typeIndex<Scene>() };
        static inline std::array write_ids_ {
            core::typeIndex<Scene>(),
            core::typeIndex<HierarchyReady>()
        };
    };
}
