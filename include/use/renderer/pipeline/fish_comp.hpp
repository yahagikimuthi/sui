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

#include "use/renderer/container.hpp"
#include "use/renderer/descriptor/descriptor.hpp"
#include "use/shader/shader.hpp"
#include "use/vk.hpp"

namespace use {
[[nodiscard]] inline auto create_fish_compute_pipeline(
    vk_context& vk, descriptor_container& descs, shader_container& shaders
) noexcept -> compute_pipeline<1> {
    auto layout = vk.device()
                      .get_pipeline_layout_creator()
                      .add_layout(vk.empty_descriptor_set_layout())
                      .add_layout(descs.fish_comp().layout())
                      .push_constant_range(sizeof(push_comp), hgn::shader_stage_flag_bits::compute)
                      .create();
    assert(layout);

    auto pipe = vk.device().create_compute_pipeline(*layout, shaders.fish_compute());
    assert(pipe);

    auto out = compute_pipeline<1>{std::move(*layout)};
    out.push(std::move(*pipe));
    return out;
}
}  // namespace use