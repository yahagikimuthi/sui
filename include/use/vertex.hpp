#pragma once

#include "use/color.hpp"
#include "use/vec.hpp"

namespace use {
struct vertex final {
    vec3 position{};
    vec3 normal{};
    rgba color{};
};
}  // namespace use