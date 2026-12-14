#pragma once

#include <array>
#include <cstdint>
#include <utility>
#include <vector>

#include "use/color.hpp"
#include "use/polygon.hpp"
#include "use/vertex.hpp"

namespace use {
struct mesh final {
    polygon                    vertices;
    std::vector<std::uint32_t> indices;
};

[[nodiscard]] inline auto create_floor() noexcept -> mesh {
    auto p = polygon{
        {vertex{.position = {.x = -1, .z = -1}, .normal = {.y = 1}, .color = white},
         vertex{.position = {.x = -1, .z = 1}, .normal = {.y = 1}, .color = red},
         vertex{.position = {.x = 1, .z = 1}, .normal = {.y = 1}, .color = green},
         vertex{.position = {.x = 1, .z = -1}, .normal = {.y = 1}, .color = blue}}

    };
    p.origin({0, 0, 0});
    p.scale(50);
    p.position({0, -10, 0});

    return {.vertices = std::move(p), .indices = {0, 1, 2, 2, 3, 0}};
}

[[nodiscard]] inline auto create_box() noexcept -> std::array<mesh, 6> {
    const auto indices = std::vector<std::uint32_t>{0, 1, 2, 2, 3, 0};

    constexpr auto p0 = vertex{.position = {.x = -5, .y = 10, .z = 5}, .color = red};
    constexpr auto p1 = vertex{.position = {.x = 5, .y = 10, .z = 5}, .color = aqua};
    constexpr auto p2 = vertex{.position = {.x = 5, .y = 5, .z = 5}, .color = fuchsia};
    constexpr auto p3 = vertex{.position = {.x = -5, .y = 5, .z = 5}, .color = purple};

    constexpr auto p4 = vertex{.position = p0.position + vec3{.z = 10}, .color = green};
    constexpr auto p5 = vertex{.position = p1.position + vec3{.z = 10}, .color = maroon};
    constexpr auto p6 = vertex{.position = p2.position + vec3{.z = 10}, .color = navy};
    constexpr auto p7 = vertex{.position = p3.position + vec3{.z = 10}, .color = lime};

    const auto front = mesh{
        .vertices =
            {vertex{.position = p0.position, .normal = {.z = -1}, .color = p0.color},
             vertex{.position = p1.position, .normal = {.z = -1}, .color = p1.color},
             vertex{.position = p2.position, .normal = {.z = -1}, .color = p2.color},
             vertex{.position = p3.position, .normal = {.z = -1}, .color = p3.color}},
        .indices = indices
    };

    const auto right = mesh{
        .vertices =
            {vertex{.position = p1.position, .normal = {.x = 1}, .color = p1.color},
             vertex{.position = p5.position, .normal = {.x = 1}, .color = p5.color},
             vertex{.position = p6.position, .normal = {.x = 1}, .color = p6.color},
             vertex{.position = p2.position, .normal = {.x = 1}, .color = p2.color}

            },
        .indices = indices
    };

    const auto left = mesh{
        .vertices =
            {vertex{.position = p4.position, .normal = {.x = -1}, .color = p4.color},
             vertex{.position = p0.position, .normal = {.x = -1}, .color = p0.color},
             vertex{.position = p3.position, .normal = {.x = -1}, .color = p3.color},
             vertex{.position = p7.position, .normal = {.x = -1}, .color = p7.color}},
        .indices = indices
    };

    const auto up = mesh{
        .vertices =
            {vertex{.position = p4.position, .normal = {.y = 1}, .color = p4.color},
             vertex{.position = p5.position, .normal = {.y = 1}, .color = p5.color},
             vertex{.position = p1.position, .normal = {.y = 1}, .color = p1.color},
             vertex{.position = p0.position, .normal = {.y = 1}, .color = p0.color}},
        .indices = indices
    };

    const auto bottom = mesh{
        .vertices =
            {vertex{.position = p7.position, .normal = {.y = -1}, .color = p7.color},
             vertex{.position = p6.position, .normal = {.y = -1}, .color = p6.color},
             vertex{.position = p2.position, .normal = {.y = -1}, .color = p2.color},
             vertex{.position = p3.position, .normal = {.y = -1}, .color = p3.color}},
        .indices = indices
    };

    const auto back = mesh{
        .vertices =
            {vertex{.position = p5.position, .normal = {.z = 1}, .color = p5.color},
             vertex{.position = p4.position, .normal = {.z = 1}, .color = p4.color},
             vertex{.position = p7.position, .normal = {.z = 1}, .color = p7.color},
             vertex{.position = p6.position, .normal = {.z = 1}, .color = p6.color}},
        .indices = indices
    };

    return {front, right, left, up, bottom, back};
}
}  // namespace use