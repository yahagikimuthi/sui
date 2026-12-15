#pragma once

#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <ranges>
#include <span>
#include <unordered_map>
#include <utility>
#include <vector>

#include "use/color.hpp"
#include "use/polygon.hpp"
#include "use/vertex.hpp"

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

template <typename Container>
    requires std::ranges::contiguous_range<Container> and std::ranges::sized_range<Container>
class vertex_container final : public Container {
  public:
    vertex_container() noexcept = default;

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
        return indices_.get_quads(static_cast<std::uint32_t>(std::ranges::size(*this)));
    }

  private:
    glm::vec3          position_{};
    glm::vec3          origin_{};
    glm::vec3          rotate_{};
    float              scale_{1.f};
    static inline auto indices_ = indices_container{};
};

using vertex_vector = vertex_container<std::vector<vertex>>;

template <std::size_t N>
using vertex_array = vertex_container<std::array<vertex, N>>;

struct mesh final {
    polygon                    vertices;
    std::vector<std::uint32_t> indices;
};

[[nodiscard]] inline auto create_floor() noexcept -> mesh {
    auto p = polygon{
        {vertex{.position = {-1, 0, -1}, .normal = {0, 1, 0}, .color = white},
         vertex{.position = {-1, 0, 1}, .normal = {0, 1, 0}, .color = red},
         vertex{.position = {1, 0, 1}, .normal = {0, 1, 0}, .color = green},
         vertex{.position = {1, 0, -1}, .normal = {0, 1, 0}, .color = blue}}

    };
    p.origin({0, 0, 0});
    p.scale(50);
    p.position({0, -10, 0});

    return {.vertices = std::move(p), .indices = {0, 1, 2, 2, 3, 0}};
}

[[nodiscard]] inline auto create_box() noexcept -> std::array<mesh, 6> {
    const auto indices = std::vector<std::uint32_t>{0, 1, 2, 2, 3, 0};

    constexpr auto p0 = vertex{.position = {-5, 10, 5}, .color = red};
    constexpr auto p1 = vertex{.position = {5, 10, 5}, .color = aqua};
    constexpr auto p2 = vertex{.position = {5, 5, 5}, .color = fuchsia};
    constexpr auto p3 = vertex{.position = {-5, 5, 5}, .color = purple};

    constexpr auto p4 = vertex{.position = p0.position + glm::vec3{0, 0, 10}, .color = green};
    constexpr auto p5 = vertex{.position = p1.position + glm::vec3{0, 0, 10}, .color = maroon};
    constexpr auto p6 = vertex{.position = p2.position + glm::vec3{0, 0, 10}, .color = navy};
    constexpr auto p7 = vertex{.position = p3.position + glm::vec3{0, 0, 10}, .color = lime};

    const auto front = mesh{
        .vertices =
            {vertex{.position = p0.position, .normal = {0, 0, -1}, .color = p0.color},
             vertex{.position = p1.position, .normal = {0, 0, -1}, .color = p1.color},
             vertex{.position = p2.position, .normal = {0, 0, -1}, .color = p2.color},
             vertex{.position = p3.position, .normal = {0, 0, -1}, .color = p3.color}},
        .indices = indices
    };

    const auto right = mesh{
        .vertices{
            vertex{.position = p1.position, .normal = {1, 0, 0}, .color = p1.color},
            vertex{.position = p5.position, .normal = {1, 0, 0}, .color = p5.color},
            vertex{.position = p6.position, .normal = {1, 0, 0}, .color = p6.color},
            vertex{.position = p2.position, .normal = {1, 0, 0}, .color = p2.color}

        },
        .indices = indices
    };

    const auto left = mesh{
        .vertices =
            {vertex{.position = p4.position, .normal = {-1, 0, 0}, .color = p4.color},
             vertex{.position = p0.position, .normal = {-1, 0, 0}, .color = p0.color},
             vertex{.position = p3.position, .normal = {-1, 0, 0}, .color = p3.color},
             vertex{.position = p7.position, .normal = {-1, 0, 0}, .color = p7.color}},
        .indices = indices
    };

    const auto up = mesh{
        .vertices =
            {vertex{.position = p4.position, .normal = {0, 1, 0}, .color = p4.color},
             vertex{.position = p5.position, .normal = {0, 1, 0}, .color = p5.color},
             vertex{.position = p1.position, .normal = {0, 1, 0}, .color = p1.color},
             vertex{.position = p0.position, .normal = {0, 1, 0}, .color = p0.color}},
        .indices = indices
    };

    const auto bottom = mesh{
        .vertices =
            {vertex{.position = p7.position, .normal = {0, -1, 0}, .color = p7.color},
             vertex{.position = p6.position, .normal = {0, -1, 0}, .color = p6.color},
             vertex{.position = p2.position, .normal = {0, -1, 0}, .color = p2.color},
             vertex{.position = p3.position, .normal = {0, -1, 0}, .color = p3.color}},
        .indices = indices
    };

    const auto back = mesh{
        .vertices =
            {vertex{.position = p5.position, .normal = {0, 0, 1}, .color = p5.color},
             vertex{.position = p4.position, .normal = {0, 0, 1}, .color = p4.color},
             vertex{.position = p7.position, .normal = {0, 0, 1}, .color = p7.color},
             vertex{.position = p6.position, .normal = {0, 0, 1}, .color = p6.color}},
        .indices = indices
    };

    return {front, right, left, up, bottom, back};
}
}  // namespace use