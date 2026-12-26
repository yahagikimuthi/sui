// This file is part of sui.

// Copyright © 2026 yahagikimuthi

// sui is free software: you can redistribute it and/or modify it under the terms of the GNU General
// Public License as published by the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.

// sui is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the
// implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General
// Public License for more details.

// You should have received a copy of the GNU General Public License along with sui. If not, see
// <https://www.gnu.org/licenses/>.

#pragma once

#include <cstdint>

#include <glm/glm.hpp>

#include "use/setting.hpp"

namespace use {
struct vertex final {
    glm::vec3 position{};
    glm::vec3 normal{};
    glm::vec2 uv{};
};

struct uniform_buffer_object final {
    alignas(16) glm::mat4 view;
    alignas(16) glm::mat4 proj;
    alignas(16) glm::vec3 camera_pos;
};

struct push_graphics final {
    alignas(16) glm::mat4 model{1.f};
};

struct fish final {
    alignas(16) glm::vec3 pos;
    alignas(16) glm::vec3 vel;
};

struct fish_cell final {
    std::uint32_t cell_id;
    std::uint32_t fish_id;
};

struct parameter final {
    float weight;
    float radius;
};

struct hash_params final {
    std::uint32_t fish_count{::use::fish_count};
    float         cell_size{12};
    std::uint32_t table_size{fish_count * 3};
};

struct sort_params final {
    std::uint32_t fish_count{::use::fish_count};
    std::uint32_t k{};
    std::uint32_t j{};
};

struct push_comp final {
    parameter     separate{.weight = 2.f, .radius = 3.f};
    parameter     alignment{.weight = 1.2f, .radius = 8.f};
    parameter     cohesion{.weight = 1.f, .radius = 12.f};
    float         max_speed{15.f};
    float         min_speed{5.f};
    float         max_force{20.f};
    float         delta_time{};
    std::uint32_t fish_count{::use::fish_count};
};

static_assert(sizeof(push_graphics) < 128);
static_assert(sizeof(push_comp) < 128);
}  // namespace use