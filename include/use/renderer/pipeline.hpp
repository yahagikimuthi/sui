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

#include "hgn/device.hpp"
#include "hgn/enums.hpp"
#include "use/renderer/container.hpp"
#include "use/renderer/descriptor.hpp"
#include "use/shader/shader.hpp"
#include "use/structs.hpp"
#include "use/vk.hpp"

namespace use {
class pipeline_container final {
  public:
    pipeline_container(
        vk_context& vk, descriptor_container& descs, shader_container& shaders
    ) noexcept
        : fish_comp_{create_fish_comp(vk, descs, shaders)},
          fish_graphics_{create_fish_graphics(vk, descs, shaders)},
          std_graphics_{create_standard_graphics(vk, descs, shaders)} {}

    [[nodiscard]] auto fish_comp() noexcept -> compute_pipeline<1>& { return fish_comp_; }

    [[nodiscard]] auto fish_graphics() noexcept -> graphics_pipeline<1>& { return fish_graphics_; }

    [[nodiscard]] auto standard_graphics() noexcept -> graphics_pipeline<1>& {
        return std_graphics_;
    }

  private:
    [[nodiscard]] static auto create_fish_comp(
        vk_context& vk, descriptor_container& descs, shader_container& shaders
    ) noexcept -> compute_pipeline<1> {
        auto layout = vk.device()
                          .get_pipeline_layout_creator()
                          .add_layout(vk.empty_descriptor_set_layout())
                          .add_layout(descs.fish_comp().layout())
                          .get_push_constant_adder()
                          .size(sizeof(push_comp))
                          .stage_flags(hgn::shader_stage_flag_bits::compute)
                          .push()
                          .create();
        assert(layout);

        auto pipe = vk.device().create_compute_pipeline(*layout, shaders.fish_compute());
        assert(pipe);

        auto out = compute_pipeline<1>{std::move(*layout)};
        out.push(std::move(*pipe));
        return out;
    }

    [[nodiscard]] static auto create_fish_graphics(
        vk_context& vk, descriptor_container& descs, shader_container& shaders
    ) noexcept -> graphics_pipeline<1> {
        auto layout = vk.device()
                          .get_pipeline_layout_creator()
                          .add_layout(descs.global().layout())
                          .add_layout(descs.fish_graphics().layout())
                          .create();
        assert(layout);

        auto pipe = vk.device()
                        .get_graphics_pipeline_creator()
                        .struct_size(sizeof(vertex))
                        .get_attribute_pusher()
                        .location(0)
                        .offset(offsetof(vertex, position))
                        .format(hgn::format::r32g32b32_sfloat)
                        .push()
                        .get_attribute_pusher()
                        .location(1)
                        .offset(offsetof(vertex, normal))
                        .format(hgn::format::r32g32b32_sfloat)
                        .push()
                        .get_attribute_pusher()
                        .location(2)
                        .offset(offsetof(vertex, uv))
                        .format(hgn::format::r32g32_sfloat)
                        .push()
                        .color_format(vk.image_format())
                        .depth_format(vk.depth_format())
                        .layout(*layout)
                        .shader(shaders.fish_vert(), hgn::shader_stage_flag_bits::vertex)
                        .shader(shaders.common_frag(), hgn::shader_stage_flag_bits::fragment)
                        .create();
        assert(pipe);

        auto out = graphics_pipeline<1>{std::move(*layout)};
        out.push(std::move(*pipe));
        return out;
    }

    [[nodiscard]] static auto create_standard_graphics(
        vk_context& vk, descriptor_container& descs, shader_container& shaders
    ) noexcept -> graphics_pipeline<1> {
        auto layout = vk.device()
                          .get_pipeline_layout_creator()
                          .add_layout(descs.global().layout())
                          .add_layout(descs.floor().layout())
                          .get_push_constant_adder()
                          .size(sizeof(push_graphics))
                          .stage_flags(hgn::shader_stage_flag_bits::vertex)
                          .push()
                          .create();
        assert(layout);

        auto pipe = vk.device()
                        .get_graphics_pipeline_creator()
                        .struct_size(sizeof(vertex))
                        .get_attribute_pusher()
                        .location(0)
                        .offset(offsetof(vertex, position))
                        .format(hgn::format::r32g32b32_sfloat)
                        .push()
                        .get_attribute_pusher()
                        .location(1)
                        .offset(offsetof(vertex, normal))
                        .format(hgn::format::r32g32b32_sfloat)
                        .push()
                        .get_attribute_pusher()
                        .location(2)
                        .offset(offsetof(vertex, uv))
                        .format(hgn::format::r32g32_sfloat)
                        .push()
                        .color_format(vk.image_format())
                        .depth_format(vk.depth_format())
                        .layout(*layout)
                        .shader(shaders.standard_vert(), hgn::shader_stage_flag_bits::vertex)
                        .shader(shaders.common_frag(), hgn::shader_stage_flag_bits::fragment)
                        .create();
        assert(pipe);

        auto out = graphics_pipeline<1>{std::move(*layout)};
        out.push(std::move(*pipe));
        return out;
    }

    compute_pipeline<1>  fish_comp_;
    graphics_pipeline<1> fish_graphics_;
    graphics_pipeline<1> std_graphics_;
};
}  // namespace use