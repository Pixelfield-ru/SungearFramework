//
// Created by stuka on 21.12.2026.
//

export module sgf.scene:active;

export namespace sgf::scene
{
    /// Entity is turned off. Missing tag means the entity is active.
    struct Disabled final
    {
    };

    /// Entity is off because it or an ancestor has Disabled.
    /// HierarchySystem writes this tag after Parent/Children are valid.
    struct DisabledInHierarchy final
    {
    };
}
