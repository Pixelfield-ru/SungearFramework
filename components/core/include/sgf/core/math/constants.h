#pragma once

#include <glm/vec3.hpp>

namespace sgf::core
{
    inline constexpr glm::vec3 kLeft3 = glm::vec3(1, 0, 0); // unused by TU PW
    inline constexpr glm::vec3 kRight3 = glm::vec3(-1, 0, 0);
    inline constexpr glm::vec3 kForward3 = glm::vec3(0, 0, -1);
    inline constexpr glm::vec3 kUp3 = glm::vec3(0, 1, 0);

    inline constexpr float kEpsilon = 1.0e-8f;
}
