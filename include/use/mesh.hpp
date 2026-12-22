// This file is part of sui.

// Copyright © 2026 yahagikimuthi

// sui is free software: you can redistribute it and/or modify it under the terms of the GNU
// General Public License as published by the Free Software Foundation, either version 3 of the
// License, or (at your option) any later version.

// sui is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even
// the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General
// Public License for more details.

// You should have received a copy of the GNU General Public License along with sui; see the
// file COPYING. If not, see <https://www.gnu.org/licenses/>.

#pragma once

#include <cassert>
#include <cstdint>
#include <initializer_list>
#include <optional>
#include <ranges>
#include <span>
#include <unordered_map>
#include <utility>
#include <vector>

#include <glm/ext.hpp>
#include <glm/glm.hpp>

#include "use/shader/macro.h"
#include "use/structs.hpp"

namespace use {
class indices_container final {
  public:
    indices_container() noexcept = default;

    [[nodiscard]] auto get_quads(const std::uint32_t vertex_count
    ) noexcept -> std::span<const std::uint32_t> {
        assert(vertex_count >= 3);

        if (quad_.contains(vertex_count)) return quad_[vertex_count];

        auto indices = std::vector<std::uint32_t>{};
        for (const auto i : std::views::indices(vertex_count / 4)) {
            const auto offset = i * 4;
            indices.emplace_back(offset);
            indices.emplace_back(offset + 1);
            indices.emplace_back(offset + 2);

            indices.emplace_back(offset);
            indices.emplace_back(offset + 2);
            indices.emplace_back(offset + 3);
        }

        quad_.emplace(vertex_count, std::move(indices));
        return quad_[vertex_count];
    }

  private:
    std::unordered_map<std::uint32_t, std::vector<std::uint32_t>> quad_;
};

class vertex_vector final : public std::vector<vertex> {
  public:
    using std::vector<vertex>::vector;
    vertex_vector() noexcept = default;

    void indices(const std::span<const std::uint32_t> indices) noexcept {
        indices_.emplace(indices.begin(), indices.end());
    }

    void position(const glm::vec3& v) noexcept { position_ = v; }

    void origin(const glm::vec3& v) noexcept { origin_ = v; }

    void rotate(const glm::vec3& v) noexcept { rotate_ = v; }

    void scale(const float v) noexcept { scale_ = v; }

    [[nodiscard]] auto model() const noexcept -> glm::mat4 {
        auto model = glm::translate(glm::mat4{1.f}, position_);

        if (rotate_[0] != 0.f) model = glm::rotate(model, rotate_[0], glm::vec3{1.f, 0.f, 0.f});
        if (rotate_[1] != 0.f) model = glm::rotate(model, rotate_[1], glm::vec3{0.f, 1.f, 0.f});
        if (rotate_[2] != 0.f) model = glm::rotate(model, rotate_[2], glm::vec3{0.f, 0.f, 1.f});

        model = glm::scale(model, glm::vec3{scale_});

        if (origin_[0] != 0.f or origin_[1] != 0.f or origin_[2] != 0.f)
            model = glm::translate(model, -origin_);

        return model;
    }

    [[nodiscard]] auto indices() noexcept -> std::span<const std::uint32_t> {
        if (indices_) return *indices_;

        return indices_container_.get_quads(static_cast<std::uint32_t>(size()));
    }

    [[nodiscard]] auto as_vector() noexcept -> std::vector<vertex>& { return *this; }

    [[nodiscard]] auto as_vector() const noexcept -> const std::vector<vertex>& { return *this; }

  private:
    std::optional<std::vector<std::uint32_t>> indices_;
    glm::vec3                                 position_{};
    glm::vec3                                 origin_{};
    glm::vec3                                 rotate_{};
    float                                     scale_{1.f};
    static inline auto                        indices_container_ = indices_container{};
};

[[nodiscard]] inline auto create_floor() noexcept -> vertex_vector {
    auto p = vertex_vector{
        vertex{.position = {-BOUND_XZ, 0, BOUND_XZ}, .normal = {0, 1, 0}},
        vertex{.position = {BOUND_XZ, 0, BOUND_XZ}, .normal = {0, 1, 0}},
        vertex{.position = {BOUND_XZ, 0, -BOUND_XZ}, .normal = {0, 1, 0}},
        vertex{.position = {-BOUND_XZ, 0, -BOUND_XZ}, .normal = {0, 1, 0}}
    };

    return p;
}
}  // namespace use