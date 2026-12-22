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

#include "use/renderer/container.hpp"
#include "use/renderer/descriptor/descriptor.hpp"
#include "use/renderer/pipeline/fish_comp.hpp"
#include "use/renderer/pipeline/fish_graphics.hpp"
#include "use/renderer/pipeline/hash.hpp"
#include "use/renderer/pipeline/sort.hpp"
#include "use/renderer/pipeline/standard_graphics.hpp"
#include "use/shader/shader.hpp"
#include "use/vk.hpp"

namespace use {
class pipeline_container final {
  public:
    pipeline_container(
        vk_context& vk, descriptor_container& descs, shader_container& shaders
    ) noexcept
        : hash_{create_hash_pipeline(vk, descs, shaders)},
          sort_{create_sort_pipeline(vk.device(), descs, shaders)},
          fish_comp_{create_fish_compute_pipeline(vk, descs, shaders)},
          fish_graphics_{create_fish_graphics_pipeline(vk, descs, shaders)},
          std_graphics_{create_standard_graphics_pipeline(vk, descs, shaders)} {}

    [[nodiscard]] auto hash() noexcept -> compute_pipeline<1>& { return hash_; }

    [[nodiscard]] auto sort() noexcept -> compute_pipeline<1>& { return sort_; }

    [[nodiscard]] auto fish_comp() noexcept -> compute_pipeline<1>& { return fish_comp_; }

    [[nodiscard]] auto fish_graphics() noexcept -> graphics_pipeline<1>& { return fish_graphics_; }

    [[nodiscard]] auto standard_graphics() noexcept -> graphics_pipeline<1>& {
        return std_graphics_;
    }

  private:
    compute_pipeline<1>  hash_;
    compute_pipeline<1>  sort_;
    compute_pipeline<1>  fish_comp_;
    graphics_pipeline<1> fish_graphics_;
    graphics_pipeline<1> std_graphics_;
};
}  // namespace use