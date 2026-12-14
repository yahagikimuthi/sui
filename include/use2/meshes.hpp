#pragma once

#include <array>

#include "use2/mesh.hpp"

namespace use {
class mesh_container final {
  public:
    mesh_container() noexcept = default;

    [[nodiscard]] auto floor() const noexcept -> const mesh& { return floor_; }

    [[nodiscard]] auto box() const noexcept -> const std::array<mesh, 6>& { return box_; }

  private:
    mesh                floor_;
    std::array<mesh, 6> box_;
};
}  // namespace use