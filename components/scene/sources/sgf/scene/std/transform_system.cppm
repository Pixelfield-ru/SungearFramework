//
// Created by stuka on 20.12.2026.
//

export module sgf.scene:system.transform_system;

import std;
import sgf.core;
import sgf.runtime;
import :hierarchy;
import :scene;
import :transform;

export namespace sgf::scene
{
    /// Rebuilds local and world transforms from TRS and hierarchy.
    struct TransformSystem final : runtime::ISystem
    {
        TransformSystem()
        {
            execution_domain_ = core::ExecutionDomain::kCurrent;
            schedule_ = runtime::SystemScheduleType::kFrame;
        }

        [[nodiscard]] std::span<const std::uint32_t> reads() const noexcept override;
        [[nodiscard]] std::span<const std::uint32_t> writes() const noexcept override;

        std::error_code execute(runtime::SystemContext& context) override;
        std::error_code initialize(runtime::SystemContext& context) override;

        /// Recomputes local model/axes and world transforms for active entities.
        static void update(Scene& scene);

    private:
        static inline std::array read_ids_ {
            core::typeIndex<Scenes>(),
            core::typeIndex<HierarchyReady>()
        };
        static inline std::array write_ids_ { core::typeIndex<TransformReady>() };
    };
}
