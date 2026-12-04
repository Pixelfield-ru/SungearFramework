module;

#include <glm/vec3.hpp>

export module sgf.core:math.constants;

export namespace sgf::core
{
    inline constexpr glm::vec3 left3 = glm::vec3(1, 0, 0); // unused by TU PW
    inline constexpr glm::vec3 right3 = glm::vec3(-1, 0, 0);
    inline constexpr glm::vec3 forward3 = glm::vec3(0, 0, -1);
    inline constexpr glm::vec3 up3 = glm::vec3(0, 1, 0);
}
