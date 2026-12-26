//
// Created by stuka on 23.12.2026.
//

export module sgf.common:render_extract_system;

import std;
import sgf.core;
import sgf.render;
import sgf.rhi;
import sgf.runtime;
import sgf.scene;
import :convert;

export namespace sgf::common::render
{
    /// When dirty is set, ExtractSystem converts every active ECS scene again.
    /// The system clears dirty after a successful conversion.
    /// context and device create the buffers, images and sampler.
    struct ExtractSettings final
    {
        const rhi::IContext* context {};
        rhi::ILogicalDevice* device {};
        bool dirty = true;
    };

    /// Converts every active ECS scene into its own render scene when ExtractSettings::dirty is set.
    /// Copies active cameras into the matching slot every frame.
    /// RenderSceneReady::scenes uses the same index as Scenes::scenes.
    struct ExtractSystem final : runtime::ISystem
    {
        ExtractSystem()
        {
            execution_domain_ = core::ExecutionDomain::kCurrent;
            schedule_ = runtime::SystemScheduleType::kFrame;
        }

        [[nodiscard]] std::span<const std::uint32_t> reads() const noexcept override;
        [[nodiscard]] std::span<const std::uint32_t> writes() const noexcept override;

        std::error_code execute(runtime::SystemContext& context) override;
        std::error_code initialize(runtime::SystemContext& context) override;

    private:
        ConvertCache cache_;

        static inline std::array read_ids_ {
            core::typeIndex<scene::Scenes>(),
            core::typeIndex<scene::TransformReady>(),
            core::typeIndex<scene::CameraReady>(),
            core::typeIndex<ExtractSettings>()
        };
        static inline std::array write_ids_ {
            core::typeIndex<sgf::render::RenderSceneReady>(),
            core::typeIndex<ExtractSettings>()
        };
    };
}
