//
// Created by stuka on 18.09.2026.
//

module;
#include <vulkan/vulkan_core.h>
#include <vulkan/vulkan.h>

module sgf.rhi;

import std;
import sgf.core;
import :vulkan.vulkan_context;
import :vulkan.vulkan_descriptor_set_layout;
import :vulkan.vulkan_errors;
import :vulkan.vulkan_logical_device;
import :vulkan.vulkan_shader;
import :vulkan.vulkan_pass;
import :vulkan.vulkan_types;

sgf::rhi::VulkanPipelineState::VulkanPipelineState(VulkanPipelineState&& other) noexcept :
    context_(std::exchange(other.context_, nullptr)),
    logical_device_(std::exchange(other.logical_device_, nullptr)),
    pass_(std::exchange(other.pass_, nullptr)),
    pipeline_layout_(std::exchange(other.pipeline_layout_, VK_NULL_HANDLE)),
    graphics_pipeline_(std::exchange(other.graphics_pipeline_, VK_NULL_HANDLE))
{

}

sgf::rhi::VulkanPipelineState::~VulkanPipelineState() noexcept
{
    destroy();
}

sgf::rhi::VulkanPipelineState& sgf::rhi::VulkanPipelineState::operator=(VulkanPipelineState&& other) noexcept
{
    if(this == std::addressof(other)) return *this;

    destroy();

    context_ = std::exchange(other.context_, nullptr);
    logical_device_ = std::exchange(other.logical_device_, nullptr);
    pass_ = std::exchange(other.pass_, nullptr);
    pipeline_layout_ = std::exchange(other.pipeline_layout_, VK_NULL_HANDLE);
    graphics_pipeline_ = std::exchange(other.graphics_pipeline_, VK_NULL_HANDLE);

    return *this;
}

void sgf::rhi::VulkanPipelineState::destroy() noexcept
{
    if(graphics_pipeline_)
    {
        vkDestroyPipeline(logical_device_->handle_, graphics_pipeline_, context_->allocator_.get());
        graphics_pipeline_ = VK_NULL_HANDLE;
    }

    if(pipeline_layout_)
    {
        vkDestroyPipelineLayout(logical_device_->handle_, pipeline_layout_, context_->allocator_.get());
        pipeline_layout_ = VK_NULL_HANDLE;
    }
}

std::error_code sgf::rhi::VulkanPipelineState::create(const PipelineStateCreateInfo& create_info) noexcept
{
    const auto* vulkan_context = static_cast<const VulkanContext*>(create_info.context);
    const auto* vulkan_logical_device = static_cast<const VulkanLogicalDevice*>(create_info.logical_device);
    const auto* vulkan_pass = static_cast<const VulkanPass*>(create_info.pass);
    const auto* vulkan_shader = static_cast<const VulkanShader*>(create_info.shader);

    std::byte stack[core::stack_optimal_size];
    std::pmr::monotonic_buffer_resource stack_resource(stack, sizeof(stack));

    context_ = vulkan_context;
    logical_device_ = vulkan_logical_device;
    pass_ = vulkan_pass;

    core::Vector<VkVertexInputBindingDescription> vk_vertex_bindings(&stack_resource);
    core::Vector<VkVertexInputAttributeDescription> vk_vertex_attribs(&stack_resource);
    for(const auto& binding : create_info.vertex_bindings)
    {
        auto& vk_binding = vk_vertex_bindings.emplace_back();
        vk_binding.binding = binding.binding;
        vk_binding.stride = binding.stride;
        vk_binding.inputRate = toVkInputRate(binding.input_rate);

        for(const auto& attribute : binding.attributes)
        {
            auto& vk_attribute = vk_vertex_attribs.emplace_back();
            vk_attribute.binding = binding.binding;
            vk_attribute.location = attribute.location;
            vk_attribute.offset = attribute.offset;
            vk_attribute.format = toVkFormat(attribute.format);
        }
    }

    VkPipelineVertexInputStateCreateInfo vertex_input_info{};
    vertex_input_info.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vertex_input_info.vertexBindingDescriptionCount = vk_vertex_bindings.size();
    vertex_input_info.pVertexBindingDescriptions = vk_vertex_bindings.data(); // Optional
    vertex_input_info.vertexAttributeDescriptionCount = vk_vertex_attribs.size();
    vertex_input_info.pVertexAttributeDescriptions = vk_vertex_attribs.data(); // Optional

    VkPipelineInputAssemblyStateCreateInfo input_assembly{};
    input_assembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    input_assembly.topology = toVkPrimitiveTopology(create_info.topology);
    input_assembly.primitiveRestartEnable = create_info.enable_primitive_restart;

    VkPipelineViewportStateCreateInfo viewport_state{};
    viewport_state.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewport_state.viewportCount = 1;
    viewport_state.pViewports = nullptr;
    viewport_state.scissorCount = 1;
    viewport_state.pScissors = nullptr;

    VkPipelineRasterizationStateCreateInfo rasterizer{};
    rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterizer.depthClampEnable = create_info.enable_depth_clamp;
    rasterizer.rasterizerDiscardEnable = create_info.enable_rasterizer_discard;
    rasterizer.polygonMode = toVkPolygonMode(create_info.polygon_mode);
    rasterizer.cullMode = toVkCullMode(create_info.cull_mode);
    rasterizer.frontFace = toVkFrontFace(create_info.front_face);
    rasterizer.depthBiasEnable = create_info.enable_depth_bias;
    rasterizer.depthBiasConstantFactor = create_info.depth_bias_constant_factor; // Optional
    rasterizer.depthBiasClamp = create_info.depth_bias_clamp; // Optional
    rasterizer.depthBiasSlopeFactor = create_info.depth_bias_slope_factor; // Optional
    rasterizer.lineWidth = 1.0f;

    VkPipelineMultisampleStateCreateInfo multisampling{};
    multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisampling.sampleShadingEnable = create_info.enable_sample_shading;
    multisampling.rasterizationSamples = toVkSampleCount(create_info.rasterization_sample_count);
    multisampling.minSampleShading = create_info.min_sample_shading; // Optional
    multisampling.pSampleMask = nullptr; // Optional
    multisampling.alphaToCoverageEnable = create_info.enable_alpha_to_coverage; // Optional
    multisampling.alphaToOneEnable = create_info.enable_alpha_to_one; // Optional

    std::array dynamic_states = {
        VK_DYNAMIC_STATE_VIEWPORT,
        VK_DYNAMIC_STATE_SCISSOR
    };

    VkPipelineDynamicStateCreateInfo dynamic_state{};
    dynamic_state.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamic_state.dynamicStateCount = dynamic_states.size();
    dynamic_state.pDynamicStates = dynamic_states.data();

    auto vulkan_blend_states = core::Vector<VkPipelineColorBlendAttachmentState>(create_info.attachments_blend_info.size(), &stack_resource);

    for(size_t i = 0; i < create_info.attachments_blend_info.size(); ++i)
    {
        const auto& blend_info = create_info.attachments_blend_info[i];

        VkPipelineColorBlendAttachmentState color_blend_attachment{};
        color_blend_attachment.colorWriteMask = toVkColorComponents(blend_info.color_write_mask);
        color_blend_attachment.blendEnable = blend_info.enable_blend;
        color_blend_attachment.srcColorBlendFactor = toVkBlendFactor(blend_info.src_color_blend_factor); // Optional
        color_blend_attachment.dstColorBlendFactor = toVkBlendFactor(blend_info.dst_color_blend_factor); // Optional
        color_blend_attachment.colorBlendOp = toVkBlendOp(blend_info.color_blend_op); // Optional
        color_blend_attachment.srcAlphaBlendFactor = toVkBlendFactor(blend_info.src_alpha_blend_factor); // Optional
        color_blend_attachment.dstAlphaBlendFactor = toVkBlendFactor(blend_info.dst_alpha_blend_factor); // Optional
        color_blend_attachment.alphaBlendOp = toVkBlendOp(blend_info.alpha_blend_op); // Optional

        vulkan_blend_states[i] = color_blend_attachment;
    }

    VkPipelineColorBlendStateCreateInfo color_blending{};
    color_blending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    color_blending.logicOpEnable = create_info.enable_logic_op;
    color_blending.logicOp = toVkLogicOp(create_info.logic_op); // Optional
    color_blending.attachmentCount = vulkan_blend_states.size();
    color_blending.pAttachments = vulkan_blend_states.data();
    color_blending.blendConstants[0] = create_info.blend_constants.x; // Optional
    color_blending.blendConstants[1] = create_info.blend_constants.y; // Optional
    color_blending.blendConstants[2] = create_info.blend_constants.z; // Optional
    color_blending.blendConstants[3] = create_info.blend_constants.w; // Optional

    core::Vector<VkDescriptorSetLayout> set_layouts(create_info.descriptor_set_layouts.size(), &stack_resource);
    for(size_t i = 0; i < create_info.descriptor_set_layouts.size(); ++i)
    {
        const auto* layout = static_cast<const VulkanDescriptorSetLayout*>(create_info.descriptor_set_layouts[i]);
        if(!layout || !layout->handle_)
        {
            return VulkanError::kInvalidArgument;
        }
        set_layouts[i] = layout->handle_;
    }

    VkPipelineLayoutCreateInfo pipeline_layout_info{};
    pipeline_layout_info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pipeline_layout_info.setLayoutCount = set_layouts.size();
    pipeline_layout_info.pSetLayouts = set_layouts.data();
    pipeline_layout_info.pushConstantRangeCount = 0; // Optional
    pipeline_layout_info.pPushConstantRanges = nullptr; // Optional

    if(vkCreatePipelineLayout(vulkan_logical_device->handle_, &pipeline_layout_info, vulkan_context->allocator_.get(), &pipeline_layout_) != VK_SUCCESS)
    {
        return VulkanError::kCannotCreatePipelineLayout;
    }

    core::Vector<VkPipelineShaderStageCreateInfo> shader_stages_info(vulkan_shader->stages_.size(), &stack_resource);
    for(size_t i = 0; i < vulkan_shader->stages_.size(); ++i)
    {
        shader_stages_info[i] = vulkan_shader->stages_[i].pipeline_stage_info;
    }

    VkPipelineDepthStencilStateCreateInfo depth_stencil {};
    depth_stencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    depth_stencil.depthTestEnable = vulkan_pass->has_depth_ ? VK_TRUE : VK_FALSE;
    depth_stencil.depthWriteEnable = vulkan_pass->has_depth_ ? VK_TRUE : VK_FALSE;
    depth_stencil.depthCompareOp = VK_COMPARE_OP_LESS;

    // todo: use other pipelines
    VkGraphicsPipelineCreateInfo pipeline_info{};
    pipeline_info.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pipeline_info.stageCount = shader_stages_info.size();
    pipeline_info.pStages = shader_stages_info.data();
    pipeline_info.pVertexInputState = &vertex_input_info;
    pipeline_info.pInputAssemblyState = &input_assembly;
    pipeline_info.pViewportState = &viewport_state;
    pipeline_info.pRasterizationState = &rasterizer;
    pipeline_info.pMultisampleState = &multisampling;
    pipeline_info.pDepthStencilState = &depth_stencil;
    pipeline_info.pColorBlendState = &color_blending;
    pipeline_info.pDynamicState = &dynamic_state; // Optional
    pipeline_info.layout = pipeline_layout_;
    pipeline_info.renderPass = vulkan_pass->handle_;
    pipeline_info.subpass = 0;
    pipeline_info.basePipelineHandle = VK_NULL_HANDLE; // Optional
    pipeline_info.basePipelineIndex = -1; // Optional

    if(vkCreateGraphicsPipelines(vulkan_logical_device->handle_, VK_NULL_HANDLE, 1, &pipeline_info, vulkan_context->allocator_.get(), &graphics_pipeline_) != VK_SUCCESS)
    {
        return VulkanError::kCannotCreatePipeline;
    }

    return {};
}
