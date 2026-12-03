#pragma once

#include <glm/glm.hpp>

namespace use {
struct shadow_ubo final {
    alignas(16) glm::mat4 light_space_matrix;
    alignas(16) glm::mat4 model;
};

struct uniform_buffer_object final {
    alignas(16) glm::mat4 view;
    alignas(16) glm::mat4 proj;
    alignas(16) glm::mat4 light_space_matrix;
    alignas(16) glm::vec3 light_dir;
};

struct push_constant final {
    alignas(16) glm::mat4 model;
};
}  // namespace use