#pragma once

#include "sui/color.hpp"
#include "sui/vec.hpp"

namespace sui {
struct vertex final {
    vec3 position{};
    vec3 normal{};
    rgba color{};

    [[nodiscard]] auto operator==(const vertex& other) const noexcept -> bool = default;
};
}  // namespace sui