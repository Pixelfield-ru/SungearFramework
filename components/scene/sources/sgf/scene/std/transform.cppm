//
// Created by stuka on 14.10.2026.
//

module;
#include <glm/vec3.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/mat4x4.hpp>

export module sgf.scene:transform;

export namespace sgf::scene
{
    struct Transform final
    {
        glm::vec3 position {};
        glm::quat rotation { 1.0f, 0.0f, 0.0f, 0.0f };
        glm::vec3 scale { 1.0f, 1.0f, 1.0f };

        glm::vec3 right { -1.0f, 0.0f, 0.0f };
        glm::vec3 forward { 0.0f, 0.0f, -1.0f };
        glm::vec3 up { 0.0f, 1.0f, 0.0f };

        glm::mat4 model { 1.0f };
    };

    struct TransformComponent final
    {
        Transform local;
        Transform world;
    };

    /// Produced by TransformSystem after world transforms are valid.
    /// CameraSystem reads this type so it runs only on ready transforms.
    struct TransformReady final
    {
    };
}
