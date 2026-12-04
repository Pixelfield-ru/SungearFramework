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
        glm::quat rotation {};
        glm::vec3 scale {};

        glm::vec3 right { -1, 0, 0 };
        glm::vec3 forward { 0, 0, -1 };
        glm::vec3 up { 0, 1, 0 };

        glm::mat4 model {};
    };

    struct TransformComponent final
    {
        Transform local;
        Transform world;
    };
}
