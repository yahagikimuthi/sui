#pragma once

#include <array>
#include <cstdint>
#include <vector>

#include <sui/color.hpp>
#include <sui/vertex.hpp>
#include "use/polygon.hpp"

namespace use {
struct mesh final {
    polygon                    vertices;
    std::vector<std::uint32_t> indices;
};

[[nodiscard]] inline auto create_floor() noexcept -> mesh {
    return {
        .vertices =
            {sui::vertex{
                 .position = {.x = -50, .y = -10, .z = -50}, .normal = {.y = 1}, .color = sui::white
             },
             sui::vertex{
                 .position = {.x = -50, .y = -10, .z = 50}, .normal = {.y = 1}, .color = sui::red
             },
             sui::vertex{
                 .position = {.x = 50, .y = -10, .z = 50}, .normal = {.y = 1}, .color = sui::green
             },
             sui::vertex{
                 .position = {.x = 50, .y = -10, .z = -50}, .normal = {.y = 1}, .color = sui::blue
             }},
        .indices = {0, 1, 2, 2, 3, 0}
    };
}

[[nodiscard]] inline auto create_box() noexcept -> std::array<mesh, 6> {
    const auto indices = std::vector<std::uint32_t>{0, 1, 2, 2, 3, 0};

    constexpr auto p0 = sui::vertex{.position = {.x = -5, .y = 10, .z = 5}, .color = sui::red};
    constexpr auto p1 = sui::vertex{.position = {.x = 5, .y = 10, .z = 5}, .color = sui::aqua};
    constexpr auto p2 = sui::vertex{.position = {.x = 5, .y = 5, .z = 5}, .color = sui::fuchsia};
    constexpr auto p3 = sui::vertex{.position = {.x = -5, .y = 5, .z = 5}, .color = sui::purple};

    constexpr auto p4 =
        sui::vertex{.position = p0.position + sui::vec3{.z = 10}, .color = sui::green};
    constexpr auto p5 =
        sui::vertex{.position = p1.position + sui::vec3{.z = 10}, .color = sui::maroon};
    constexpr auto p6 =
        sui::vertex{.position = p2.position + sui::vec3{.z = 10}, .color = sui::navy};
    constexpr auto p7 =
        sui::vertex{.position = p3.position + sui::vec3{.z = 10}, .color = sui::lime};

    const auto front = mesh{
        .vertices =
            {sui::vertex{.position = p0.position, .normal = {.z = -1}, .color = p0.color},
             sui::vertex{.position = p1.position, .normal = {.z = -1}, .color = p1.color},
             sui::vertex{.position = p2.position, .normal = {.z = -1}, .color = p2.color},
             sui::vertex{.position = p3.position, .normal = {.z = -1}, .color = p3.color}},
        .indices = indices
    };

    const auto right = mesh{
        .vertices =
            {sui::vertex{.position = p1.position, .normal = {.x = 1}, .color = p1.color},
             sui::vertex{.position = p5.position, .normal = {.x = 1}, .color = p5.color},
             sui::vertex{.position = p6.position, .normal = {.x = 1}, .color = p6.color},
             sui::vertex{.position = p2.position, .normal = {.x = 1}, .color = p2.color}

            },
        .indices = indices
    };

    const auto left = mesh{
        .vertices =
            {sui::vertex{.position = p4.position, .normal = {.x = -1}, .color = p4.color},
             sui::vertex{.position = p0.position, .normal = {.x = -1}, .color = p0.color},
             sui::vertex{.position = p3.position, .normal = {.x = -1}, .color = p3.color},
             sui::vertex{.position = p7.position, .normal = {.x = -1}, .color = p7.color}},
        .indices = indices
    };

    const auto up = mesh{
        .vertices =
            {sui::vertex{.position = p4.position, .normal = {.y = 1}, .color = p4.color},
             sui::vertex{.position = p5.position, .normal = {.y = 1}, .color = p5.color},
             sui::vertex{.position = p1.position, .normal = {.y = 1}, .color = p1.color},
             sui::vertex{.position = p0.position, .normal = {.y = 1}, .color = p0.color}},
        .indices = indices
    };

    const auto bottom = mesh{
        .vertices =
            {sui::vertex{.position = p7.position, .normal = {.y = -1}, .color = p7.color},
             sui::vertex{.position = p6.position, .normal = {.y = -1}, .color = p6.color},
             sui::vertex{.position = p2.position, .normal = {.y = -1}, .color = p2.color},
             sui::vertex{.position = p3.position, .normal = {.y = -1}, .color = p3.color}},
        .indices = indices
    };

    const auto back = mesh{
        .vertices =
            {sui::vertex{.position = p5.position, .normal = {.z = 1}, .color = p5.color},
             sui::vertex{.position = p4.position, .normal = {.z = 1}, .color = p4.color},
             sui::vertex{.position = p7.position, .normal = {.z = 1}, .color = p7.color},
             sui::vertex{.position = p6.position, .normal = {.z = 1}, .color = p6.color}},
        .indices = indices
    };

    return {front, right, left, up, bottom, back};
}
}  // namespace use