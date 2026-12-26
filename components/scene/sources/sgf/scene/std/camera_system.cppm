//
// Created by stuka on 21.12.2026.
//

export module sgf.scene:system.camera_system;

import std;
import sgf.core;
import sgf.runtime;
import :camera;
import :scene;
import :transform;

export namespace sgf::scene
{
    /// Rebuilds view and projection matrices for every camera.
    struct CameraSystem final : runtime::ISystem
    {
        CameraSystem()
        {
            execution_domain_ = core::ExecutionDomain::kCurrent;
            schedule_ = runtime::SystemScheduleType::kFrame;
        }

        [[nodiscard]] std::span<const std::uint32_t> reads() const noexcept override;
        [[nodiscard]] std::span<const std::uint32_t> writes() const noexcept override;

        std::error_code execute(runtime::SystemContext& context) override;
        std::error_code initialize(runtime::SystemContext& context) override;

        /// Recomputes view and projection matrices for every camera.
        static void update(Scene& scene, const Viewport& viewport);

    private:
        static inline std::array read_ids_ {
            core::typeIndex<Scenes>(),
            core::typeIndex<TransformReady>(),
            core::typeIndex<Viewport>()
        };

        static inline std::array write_ids_ { core::typeIndex<CameraReady>() };
    };
}
