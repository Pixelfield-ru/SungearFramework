//
// Created by stuka on 12.10.2026.
//

module;
#include <slang-com-ptr.h>

module sgf.rhi;

import std;
import sgf.core;

void sgf::rhi::SlangCompiledShader::getIR(ShaderStageType stage_type, const void** ir_buffer, size_t* ir_size)
{
    *ir_buffer = entry_points[stage_type].spirv_code->getBufferPointer();
    *ir_size = entry_points[stage_type].spirv_code->getBufferSize();
}
