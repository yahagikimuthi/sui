#pragma once

#include <glm/glm.hpp>

namespace use {
struct vertex final {
    glm::vec3                 position{};
    glm::vec3                 normal{};
    glm::vec<4, std::uint8_t> color{};
};

struct uv_vertex final {
    glm::vec3 position{};
    glm::vec3 normal{};
    glm::vec2 uv{};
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

struct parameter final {
    float weight;
    float radius;
};

struct push_comp final {
    parameter separate{.weight = 2.f, .radius = 3.f};
    parameter alignment{.weight = 1.2f, .radius = 8.f};
    parameter cohesion{.weight = 1.f, .radius = 12.f};
    float     max_speed{15.f};
    float     min_speed{5.f};
    float     max_force{20.f};
    float     delta_time{};
};

static_assert(sizeof(push_graphics) < 128);
static_assert(sizeof(push_comp) < 128);
}  // namespace use