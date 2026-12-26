//
// Created by stuka on 27.12.2026.
//

module;
#include <glm/mat4x4.hpp>

export module sgf.common:render_info;

import std;
import sgf.rhi;

export namespace sgf::render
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
}
