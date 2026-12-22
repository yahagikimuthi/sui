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

#include <expected>

#include "hgn/buffer.hpp"
#include "hgn/enums.hpp"
#include "hgn/image.hpp"
#include "use/renderer/buffer.hpp"
#include "use/renderer/container.hpp"
#include "use/renderer/mesh_container.hpp"
#include "use/shader/macro.h"
#include "use/vk.hpp"

namespace use {
class descriptor_container final {
  public:
    descriptor_container(vk_context& vk, buffer_container& buffers, mesh_container& meshes)
        : global_{create_global(vk, buffers.uniform(), meshes.sampler())},
          floor_{create_floor(vk, meshes.white_image().view())},
          fish_comp_{create_fish_comp(vk, buffers)},
          fish_graphics_{create_fish_render(vk, buffers, meshes.fish_image().view())} {}

    [[nodiscard]] auto global() noexcept -> descriptor<1>& { return global_; }

    [[nodiscard]] auto floor() noexcept -> descriptor<1>& { return floor_; }

    [[nodiscard]] auto fish_comp() noexcept -> descriptor<2>& { return fish_comp_; }

    [[nodiscard]] auto fish_graphics() noexcept -> descriptor<2>& { return fish_graphics_; }

  private:
    [[nodiscard]] static auto create_global(
        vk_context& vk, hgn::buffer& uniform, hgn::sampler& sampler
    ) noexcept -> descriptor<1> {
        auto layout =
            vk.device()
                .get_descriptor_set_layout_creator()
                .get_binding_pusher()
                .binding(BINDING_GLOBAL_CAMERA)
                .shader_stage(
                    hgn::shader_stage_flag_bits::vertex | hgn::shader_stage_flag_bits::fragment
                )
                .type(hgn::descriptor_type::uniform_buffer)
                .push()
                .get_binding_pusher()
                .binding(BINDING_GLOBAL_SAMPLER)
                .shader_stage(hgn::shader_stage_flag_bits::fragment)
                .type(hgn::descriptor_type::sampler)
                .push()
                .create();
        assert(layout);

        auto desc = descriptor<1>{std::move(*layout)};

        auto set = vk.descriptor_pool().get_descriptor_set(desc.layout());
        assert(set);

        set->get_writer()
            .get_pusher()
            .binding(BINDING_GLOBAL_CAMERA)
            .type(hgn::descriptor_type::uniform_buffer)
            .buffer(uniform)
            .push()
            .get_pusher()
            .binding(BINDING_GLOBAL_SAMPLER)
            .type(hgn::descriptor_type::sampler)
            .sampler(sampler)
            .push()
            .write();

        desc.push(*set);

        return desc;
    }

    [[nodiscard]] static auto create_fish_comp(vk_context& vk, buffer_container& buffers) noexcept
        -> descriptor<2> {
        auto layout = vk.device()
                          .get_descriptor_set_layout_creator()
                          .get_binding_pusher()
                          .binding(BINDING_MATERIAL_COMP_IN)
                          .shader_stage(hgn::shader_stage_flag_bits::compute)
                          .type(hgn::descriptor_type::storage_buffer)
                          .push()
                          .get_binding_pusher()
                          .binding(BINDING_MATERIAL_COMP_OUT)
                          .shader_stage(hgn::shader_stage_flag_bits::compute)
                          .type(hgn::descriptor_type::storage_buffer)
                          .push()
                          .create();
        assert(layout);

        auto desc = descriptor<2>{std::move(*layout)};

        auto set1 = vk.descriptor_pool().get_descriptor_set(desc.layout());
        auto set2 = vk.descriptor_pool().get_descriptor_set(desc.layout());
        assert(set1 and set2);

        set1->get_writer()
            .get_pusher()
            .binding(BINDING_MATERIAL_COMP_IN)
            .type(hgn::descriptor_type::storage_buffer)
            .buffer(buffers.storage(0))
            .push()
            .get_pusher()
            .binding(BINDING_MATERIAL_COMP_OUT)
            .type(hgn::descriptor_type::storage_buffer)
            .buffer(buffers.storage(1))
            .push()
            .write();

        set2->get_writer()
            .get_pusher()
            .binding(BINDING_MATERIAL_COMP_IN)
            .type(hgn::descriptor_type::storage_buffer)
            .buffer(buffers.storage(1))
            .push()
            .get_pusher()
            .binding(BINDING_MATERIAL_COMP_OUT)
            .type(hgn::descriptor_type::storage_buffer)
            .buffer(buffers.storage(0))
            .push()
            .write();

        desc.push(*set1);
        desc.push(*set2);

        return desc;
    }

    [[nodiscard]] static auto create_fish_render(
        vk_context& vk, buffer_container& buffers, hgn::image_view& fish_view
    ) noexcept -> descriptor<2> {
        auto layout = vk.device()
                          .get_descriptor_set_layout_creator()
                          .get_binding_pusher()
                          .binding(BINDING_MATERIAL_COMP_RESULT)
                          .shader_stage(hgn::shader_stage_flag_bits::vertex)
                          .type(hgn::descriptor_type::storage_buffer)
                          .push()
                          .get_binding_pusher()
                          .binding(BINDING_MATERIAL_TEXTURE)
                          .type(hgn::descriptor_type::sampled_image)
                          .shader_stage(hgn::shader_stage_flag_bits::fragment)
                          .push()
                          .create();
        assert(layout);

        auto desc = descriptor<2>{std::move(*layout)};

        auto set1 = vk.descriptor_pool().get_descriptor_set(desc.layout());
        auto set2 = vk.descriptor_pool().get_descriptor_set(desc.layout());
        assert(set1 and set2);

        set1->get_writer()
            .get_pusher()
            .binding(BINDING_MATERIAL_COMP_RESULT)
            .type(hgn::descriptor_type::storage_buffer)
            .buffer(buffers.storage(1))
            .push()
            .get_pusher()
            .binding(BINDING_MATERIAL_TEXTURE)
            .type(hgn::descriptor_type::sampled_image)
            .image(fish_view)
            .push()
            .write();
        desc.push(*set1);

        set2->get_writer()
            .get_pusher()
            .binding(BINDING_MATERIAL_COMP_RESULT)
            .type(hgn::descriptor_type::storage_buffer)
            .buffer(buffers.storage(0))
            .push()
            .get_pusher()
            .binding(BINDING_MATERIAL_TEXTURE)
            .type(hgn::descriptor_type::sampled_image)
            .image(fish_view)
            .push()
            .write();
        desc.push(*set2);

        return desc;
    }

    [[nodiscard]] static auto create_floor(vk_context& vk, hgn::image_view& white_img) noexcept
        -> descriptor<1> {
        auto layout = vk.device()
                          .get_descriptor_set_layout_creator()
                          .get_binding_pusher()
                          .binding(BINDING_MATERIAL_TEXTURE)
                          .type(hgn::descriptor_type::sampled_image)
                          .shader_stage(hgn::shader_stage_flag_bits::fragment)
                          .push()
                          .create();
        assert(layout);

        auto desc = descriptor<1>{std::move(*layout)};

        auto set = vk.descriptor_pool().get_descriptor_set(desc.layout());
        assert(set);

        set->get_writer()
            .get_pusher()
            .binding(BINDING_MATERIAL_TEXTURE)
            .type(hgn::descriptor_type::sampled_image)
            .image(white_img)
            .push()
            .write();

        desc.push(*set);

        return desc;
    }

    descriptor<1> global_;
    descriptor<1> floor_;
    descriptor<2> fish_comp_;
    descriptor<2> fish_graphics_;
};
}  // namespace use