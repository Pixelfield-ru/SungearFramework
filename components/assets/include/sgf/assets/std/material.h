//
// Created by stuka on 16.11.2026.
//

#pragma once

#include <array>

#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

#include "sgf/assets/handle.h"
#include "sgf/assets/std/image.h"
#include "sgf/shading/alpha_mode.h"
#include "sgf/shading/texture_type.h"

namespace sgf::assets
{
    struct Material final
    {
        glm::vec4 base_color = glm::vec4(1);
        float metallic {};
        float roughness {};
        glm::vec3 emissive = glm::vec3(1.0f);
        float alpha_cutoff {};
        bool double_sided {};
        shading::AlphaMode alpha_mode = shading::AlphaMode::kOpaque;

        /// Empty handle means the slot is unused. Index is shading::TextureType.
        std::array<Handle<Image>, shading::texture_slot_count> textures {};
    };
}