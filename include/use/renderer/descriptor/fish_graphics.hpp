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
#include "use/vk.hpp"

namespace use {
[[nodiscard]] inline auto create_fish_graphics_descriptor(
    vk_context& vk, buffer_container& buffers, hgn::image_view& fish_view
) noexcept -> descriptor<2> {
    auto layout = vk.device()
                      .get_descriptor_set_layout_creator()
                      .push_binding(BINDING_MATERIAL_COMP_RESULT)
                      .shader_stage(hgn::shader_stage_flag_bits::vertex)
                      .type(hgn::descriptor_type::storage_buffer)
                      .push()
                      .push_binding(BINDING_MATERIAL_TEXTURE)
                      .type(hgn::descriptor_type::sampled_image)
                      .shader_stage(hgn::shader_stage_flag_bits::fragment)
                      .push()
                      .create();
    assert(layout);

    auto desc = descriptor<2>{std::move(*layout)};

    auto set1 = vk.descriptor_pool().get_descriptor_set(desc.layout());
    auto set2 = vk.descriptor_pool().get_descriptor_set(desc.layout());
    assert(set1 and set2);

    set1->get_updator()
        .push_binding(BINDING_MATERIAL_COMP_RESULT)
        .type(hgn::descriptor_type::storage_buffer)
        .buffer(buffers.storage(1))
        .push()
        .push_binding(BINDING_MATERIAL_TEXTURE)
        .type(hgn::descriptor_type::sampled_image)
        .image(fish_view)
        .push()
        .update();
    desc.push(*set1);

    set2->get_updator()
        .push_binding(BINDING_MATERIAL_COMP_RESULT)
        .type(hgn::descriptor_type::storage_buffer)
        .buffer(buffers.storage(0))
        .push()
        .push_binding(BINDING_MATERIAL_TEXTURE)
        .type(hgn::descriptor_type::sampled_image)
        .image(fish_view)
        .push()
        .update();
    desc.push(*set2);

    return desc;
}
}  // namespace use