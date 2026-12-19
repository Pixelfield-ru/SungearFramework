//
// Created by stuka on 02.09.2026.
//

module;
#include <slang-com-ptr.h>

export module sgf.rhi:slang.slang_compiler;

import std;
import :shader_compiler;

export namespace sgf::rhi
{
    struct SlangShaderCompiler final : public IShaderCompiler
    {
        std::error_code compileShader(const IContext& context, ICompiledShader& compiled_shader,
                                      const std::filesystem::path& shader_path) override;

        static Slang::ComPtr<slang::IGlobalSession> globalSession() noexcept;
    };
}
