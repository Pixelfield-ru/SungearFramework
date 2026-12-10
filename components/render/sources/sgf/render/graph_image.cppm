//
// Created by stuka on 02.12.2026.
//

module;
#include <glm/vec3.hpp>

export module sgf.render:graph_image;

import std;
import sgf.rhi;
import sgf.core;
import :graph_slot;

export namespace sgf::render
{
    /// Image slot stored in SystemContext.
    /// A concrete image resource derives from this and keeps it as the first base.
    struct GraphImage : GraphSlot
    {
        GraphImage() :
            GraphSlot(core::typeIndex<GraphImage>())
        { }

        rhi::IImage* image {};
        rhi::IImageView* view {};
        glm::uvec3 extent {};
        rhi::Format format = rhi::Format::kUnknown;
        rhi::ImageUsage usage = rhi::ImageUsage::kColorAttachment | rhi::ImageUsage::kSampled;
        /// Layout restored after the last use of an imported image.
        rhi::ImageLayout imported_layout = rhi::ImageLayout::kPresent;

        [[nodiscard]] std::error_code validate() const noexcept
        {
            if(extent.x == 0 || extent.y == 0) return core::Error::kInvalidArgument;
            return {};
        }

        [[nodiscard]] bool matches(const core::UniquePtr<rhi::IImage>& item) const noexcept
        {
            return item
                && item->valid()
                && item->extent() == extent
                && item->format() == format
                && item->usage() == usage;
        }

        void bind(core::UniquePtr<rhi::IImage>& item) noexcept
        {
            image = item.get();
            view = image ? image->view() : nullptr;
        }

        void unbind() noexcept
        {
            image = {};
            view = {};
        }
    };
}
