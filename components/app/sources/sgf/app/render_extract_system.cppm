//
// Created by stuka on 23.12.2026.
//

export module sgf.app:render_extract_system;

import std;
import sgf.core;
import sgf.render;
import sgf.rhi;
import sgf.runtime;
import sgf.scene;
import :convert;

export namespace sgf::app
{
    /// When dirty is set, RenderExtractSystem converts the ECS scene again.
    /// The system clears dirty after a successful conversion.
    /// context and device create the buffers, images and sampler.
    struct RenderExtractSettings final
    {
        const rhi::IContext* context {};
        rhi::ILogicalDevice* device {};
        bool dirty = true;
    };

    /// Converts the ECS scene into a render scene when ExtractSettings::dirty is set.
    struct RenderExtractSystem final : runtime::ISystem
    {
        RenderExtractSystem()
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
            core::typeIndex<scene::Scene>(),
            core::typeIndex<scene::TransformReady>(),
            core::typeIndex<RenderExtractSettings>()
        };
        static inline std::array write_ids_ {
            core::typeIndex<render::RenderSceneReady>(),
            core::typeIndex<RenderExtractSettings>()
        };
    };
}
