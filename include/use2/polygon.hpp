#pragma once

#include <cstddef>
#include <initializer_list>
#include <span>
#include <utility>
#include <vector>

#include <glm/ext.hpp>
#include <glm/glm.hpp>

#include "sui/vertex.hpp"

namespace use {
class polygon final {
  public:
    polygon() noexcept = default;

    polygon(const std::span<const sui::vertex> vertices) noexcept
        : vertices_(vertices.begin(), vertices.end()) {}

    polygon(const std::initializer_list<const sui::vertex> vertices) noexcept
        : vertices_(vertices.begin(), vertices.end()) {}

    auto position(const glm::vec3& pos) noexcept -> polygon& {
        position_ = pos;
        return *this;
    }

    auto origin(const glm::vec3& o) noexcept -> polygon& {
        origin_ = o;
        return *this;
    }

    auto rotate(const glm::vec3& r) noexcept -> polygon& {
        rotate_ = r;
        return *this;
    }

    auto scale(const float s) noexcept -> polygon& {
        scale_ = s;
        return *this;
    }

    void reserve(const std::size_t n) noexcept { vertices_.reserve(n); }

    template <typename... Args>
        requires std::is_constructible_v<sui::vertex, Args...>
    void emplace_back(Args&&... args) noexcept {
        vertices_.emplace_back(std::forward<Args>(args)...);
    }

    [[nodiscard]] auto size() const noexcept -> std::size_t { return vertices_.size(); }

    [[nodiscard]] auto empty() const noexcept -> bool { return vertices_.empty(); }

    [[nodiscard]] auto data() noexcept -> sui::vertex* { return vertices_.data(); }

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

    [[nodiscard]] auto get() const noexcept -> std::span<const sui::vertex> { return vertices_; }

  private:
    std::vector<sui::vertex> vertices_;
    glm::vec3                position_{};
    glm::vec3                origin_{};
    glm::vec3                rotate_{};
    float                    scale_{1.f};
};
}  // namespace use