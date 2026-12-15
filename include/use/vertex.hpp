#pragma once

#include <cstdint>

#include <glm/glm.hpp>

namespace use {
struct vertex final {
    glm::vec3                 position{};
    glm::vec3                 normal{};
    glm::vec<4, std::uint8_t> color{};
};
}  // namespace use