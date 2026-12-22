// This file is part of sui.

// Copyright © 2026 yahagikimuthi

// sui is free software: you can redistribute it and/or modify it under the terms of the GNU General
// Public License as published by the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.

// sui is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the
// implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General
// Public License for more details.

// You should have received a copy of the GNU General Public License along with sui; see the file
// COPYING. If not, see <https://www.gnu.org/licenses/>.

#pragma once

#include "use/renderer/buffer.hpp"
#include "use/renderer/container.hpp"
#include "use/renderer/descriptor/fish_comp.hpp"
#include "use/renderer/descriptor/fish_graphics.hpp"
#include "use/renderer/descriptor/floor.hpp"
#include "use/renderer/descriptor/global.hpp"
#include "use/renderer/descriptor/hash.hpp"
#include "use/renderer/descriptor/sort.hpp"
#include "use/renderer/mesh_container.hpp"
#include "use/vk.hpp"

namespace use {
class descriptor_container final {
  public:
    descriptor_container(vk_context& vk, buffer_container& buffers, mesh_container& meshes)
        : global_{create_global_descriptor(vk, buffers.uniform(), meshes.sampler())},
          floor_{create_floor_descriptor(vk, meshes.white_image().view())},
          hash_{create_hash_descriptor(vk, buffers)},
          sort_{create_sort_descriptor(vk, buffers)},
          fish_comp_{create_fish_compute_descriptor(vk, buffers)},
          fish_graphics_{create_fish_graphics_descriptor(vk, buffers, meshes.fish_image().view())} {
    }

    [[nodiscard]] auto global() noexcept -> descriptor<1>& { return global_; }

    [[nodiscard]] auto floor() noexcept -> descriptor<1>& { return floor_; }

    [[nodiscard]] auto hash() noexcept -> descriptor<2>& { return hash_; }

    [[nodiscard]] auto sort() noexcept -> descriptor<1>& { return sort_; }

    [[nodiscard]] auto fish_comp() noexcept -> descriptor<2>& { return fish_comp_; }

    [[nodiscard]] auto fish_graphics() noexcept -> descriptor<2>& { return fish_graphics_; }

  private:
    descriptor<1> global_;
    descriptor<1> floor_;
    descriptor<2> hash_;
    descriptor<1> sort_;
    descriptor<2> fish_comp_;
    descriptor<2> fish_graphics_;
};
}  // namespace use