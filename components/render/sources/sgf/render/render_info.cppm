//
// Created by stuka on 27.12.2026.
//

module;
#include <glm/mat4x4.hpp>

export module sgf.common:render_info;

import std;
import sgf.rhi;

export namespace sgf::common::render
{
    struct RenderInfo final
    {
        rhi::IContext* context {};
        rhi::ILogicalDevice* device {};
        rhi::IShaderCompiler* compiler {};
        platform::Window* window {};
        std::filesystem::path shaders;
        rhi::Format swapchain_format = rhi::Format::kBgra8Unorm;
    };

    struct CameraInfo final
    {
        glm::mat4 view_projection { 1.0f };
        glm::mat4 world { 1.0f };
    };
}
