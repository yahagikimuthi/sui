#pragma once

#include <expected>

#include "akr/akr.hpp"
#include "use/mesh.hpp"
#include "use/obj.hpp"

namespace use {
class mesh_container final {
  public:
    [[nodiscard]] static auto create() noexcept -> std::expected<mesh_container, akr::error> {
        auto fish = load_ply("../include/assets/fish.ply");
        if (not fish) return akr::throw_runtime("Failed to load fish.");

        return mesh_container{std::move(*fish)};
    }

    [[nodiscard]] auto floor() noexcept -> vertex_vector& { return floor_; }

    [[nodiscard]] auto fish() noexcept -> vertex_vector& { return fish_; }

  private:
    explicit mesh_container(vertex_vector fish) noexcept : fish_{std::move(fish)} {}

    vertex_vector floor_{create_floor()};
    vertex_vector fish_;
};
}  // namespace use