//
// Created by stuka on 21.12.2026.
//

export module sgf.common:mesh_component;

import sgf.assets;

export namespace sgf::common::render
{
    /// Mesh of a model attached to an entity.
    /// An empty material uses the primitive materials of the model.
    struct MeshComponent final
    {
        assets::Handle<assets::Model> model;
        std::uint32_t mesh {};
        assets::Handle<assets::Material> material;
        bool visible = true;
    };
}
