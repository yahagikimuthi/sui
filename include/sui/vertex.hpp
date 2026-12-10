#pragma once

#include <cstddef>
#include <functional>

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

namespace std {
template <>
struct hash<sui::vertex> {
  public:
    constexpr auto operator()(const sui::vertex& v) const noexcept -> std::size_t {
        static thread_local constinit auto h = 1uz;

        h = combine(h, v.position.x);
        h = combine(h, v.position.y);
        h = combine(h, v.position.z);
        h = combine(h, v.normal.x);
        h = combine(h, v.normal.y);
        h = combine(h, v.normal.z);
        h = combine(h, v.color.r);
        h = combine(h, v.color.g);
        h = combine(h, v.color.b);
        h = combine(h, v.color.a);
        return h;
    }

  private:
    [[nodiscard]] static constexpr auto combine(std::size_t h, const float f) noexcept
        -> std::size_t {
        h ^= std::hash<float>{}(f) + 0x9e3779b9 + (h << 6) + (h >> 2);
        return h;
    }
};
}  // namespace std