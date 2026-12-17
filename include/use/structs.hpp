#pragma once

#include <glm/glm.hpp>

namespace use {
struct vertex final {
    glm::vec3                 position{};
    glm::vec3                 normal{};
    glm::vec<4, std::uint8_t> color{};
};

struct uniform_buffer_object final {
    alignas(16) glm::mat4 view;
    alignas(16) glm::mat4 proj;
};

struct push_graphics final {
    alignas(16) glm::mat4 model{1.f};
};

struct fish final {
    alignas(16) glm::vec3 pos;
    alignas(16) glm::vec3 vel;
};

struct adjustment final {
    float adjust;
    float radius;
};

struct push_comp final {
    float      delta_time;
    adjustment separate;
};
}  // namespace use