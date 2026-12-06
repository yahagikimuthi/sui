#pragma once

#include <glm/glm.hpp>

namespace use {
struct uniform_buffer_object final {
    alignas(16) glm::mat4 view;
    alignas(16) glm::mat4 proj;
};

struct push_constant final {
    alignas(16) glm::mat4 model{1.f};
};
}  // namespace use