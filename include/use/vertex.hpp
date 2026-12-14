#pragma once

#include <glm/glm.hpp>

namespace use {
struct vertex final {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec3 color;
};
}  // namespace use