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

#include "hgn/buffer.hpp"
#include "hgn/image.hpp"
#include "use/renderer/container.hpp"
#include "use/vk.hpp"

namespace use {
[[nodiscard]] inline auto create_global_descriptor(
    vk_context& vk, hgn::buffer& uniform, hgn::sampler& sampler
) noexcept -> descriptor<1> {
    auto layout =
        vk.device()
            .get_descriptor_set_layout_creator()
            .push_binding(BINDING_GLOBAL_CAMERA)
            .shader_stage(
                hgn::shader_stage_flag_bits::vertex | hgn::shader_stage_flag_bits::fragment
            )
            .type(hgn::descriptor_type::uniform_buffer)
            .push()
            .push_binding(BINDING_GLOBAL_SAMPLER)
            .shader_stage(hgn::shader_stage_flag_bits::fragment)
            .type(hgn::descriptor_type::sampler)
            .push()
            .create();
    assert(layout);

    auto desc = descriptor<1>{std::move(*layout)};

    auto set = vk.descriptor_pool().get_descriptor_set(desc.layout());
    assert(set);

    set->get_updator()
        .push_binding(BINDING_GLOBAL_CAMERA)
        .type(hgn::descriptor_type::uniform_buffer)
        .buffer(uniform)
        .push()
        .push_binding(BINDING_GLOBAL_SAMPLER)
        .type(hgn::descriptor_type::sampler)
        .sampler(sampler)
        .push()
        .update();

    desc.push(*set);

    return desc;
}
}  // namespace use