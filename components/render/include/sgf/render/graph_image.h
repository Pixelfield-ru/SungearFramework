//
// Created by stuka on 02.12.2026.
//

#pragma once

#include <glm/vec3.hpp>

#include "sgf/core/memory.h"
#include "sgf/rhi/image_view.h"
#include "sgf/rhi/image.h"

// todo: review
namespace sgf::render
{
    /// Image slot stored in SystemContext.
    /// A graph resource type derives from this and keeps it as the first base,
    /// so the scheduler can reach the image through the type-erased slot.
    /// imported images (swapchain, history) stay out of the pool.
    struct GraphImage
    {
        rhi::IImage* image {};
        rhi::IImageView* view {};
        glm::uvec3 extent {};
        rhi::Format format = rhi::Format::kUnknown;
        rhi::ImageUsage usage = rhi::ImageUsage::kColorAttachment | rhi::ImageUsage::kSampled;
        bool imported = false;
    };

    /// Object kept by the render image pool. Extent, format, and usage live on the image.
    struct PooledImage
    {
        core::UniquePtr<rhi::IImage> image;
    };

    [[nodiscard]] inline GraphImage* graphImage(void* object) noexcept
    {
        return static_cast<GraphImage*>(object);
    }
}
