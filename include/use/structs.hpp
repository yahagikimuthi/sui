#pragma once

#include <glm/glm.hpp>

namespace use {
struct uniform_buffer_object final {
    alignas(16) glm::mat4 view{1.f};
    alignas(16) glm::mat4 proj{1.f};
};

struct push_constant final {
    alignas(16) glm::mat4 model{1.f};
};
}  // namespace use