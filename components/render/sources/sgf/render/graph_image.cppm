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
import :resource_access;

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

        [[nodiscard]] std::error_code barrier(rhi::ICommandBuffer* commands, ResourceAccess access) override
        {
            if(!image) return core::Error::kUninitialized;

            const auto layout = imageLayout(access);

            // A later write in the same layout still needs a barrier.
            if(image->layout() == layout && isWrite(access))
            {
                if(!commands) return core::Error::kUninitialized;
                return commands->transitionImageLayout(*image, layout);
            }

            if(image->layout() == layout) return {};
            if(!commands) return core::Error::kUninitialized;
            return commands->transitionImageLayout(*image, layout);
        }

        [[nodiscard]] void* object() const noexcept override
        {
            return image;
        }

        [[nodiscard]] std::error_code validate() const noexcept override
        {
            if(extent.x == 0 || extent.y == 0) return core::Error::kInvalidArgument;
            return {};
        }

        [[nodiscard]] std::error_code restore(rhi::ICommandBuffer* commands) override
        {
            if(!image) return core::Error::kUninitialized;
            if(image->layout() == imported_layout) return {};
            if(!commands) return core::Error::kUninitialized;
            return commands->transitionImageLayout(*image, imported_layout);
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

        void unbind() noexcept override
        {
            image = {};
            view = {};
        }
    };
}
