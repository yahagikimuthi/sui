#pragma once

#include <expected>

#include "akr/akr.hpp"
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
    [[nodiscard]] static auto create(
        vk_context& vk, descriptor_container& descriptors, shader_container& shaders
    ) noexcept -> std::expected<pipeline_container, akr::error> {
        auto fish_comp = create_fish_comp(vk, descriptors, shaders);
        if (not fish_comp)
            return fish_comp.error().rethrow_runtime("Failed to create fish compute pipeline.");

        auto fish_render = create_fish_render(vk, descriptors, shaders);
        if (not fish_render)
            return fish_render.error().rethrow_runtime("Failed to create fish graphics pipeline.");

        auto std_render = create_standard_graphics(vk, descriptors, shaders);
        if (not std_render)
            return std_render.error().rethrow_runtime("Failed to create standard graphics pipeline."
            );

        return pipeline_container{
            std::move(*fish_comp), std::move(*fish_render), std::move(*std_render)
        };
    }

    [[nodiscard]] auto fish_comp() noexcept -> compute_pipeline<1>& { return fish_comp_; }

    [[nodiscard]] auto fish_rendering() noexcept -> graphics_pipeline<1>& { return fish_graphics_; }

    [[nodiscard]] auto standard_graphics() noexcept -> graphics_pipeline<1>& {
        return std_graphics_;
    }

  private:
    pipeline_container(
        compute_pipeline<1>  fish_comp,
        graphics_pipeline<1> fish_graphics,
        graphics_pipeline<1> std_graphics
    ) noexcept
        : fish_comp_{std::move(fish_comp)},
          fish_graphics_{std::move(fish_graphics)},
          std_graphics_{std::move(std_graphics)} {}

    [[nodiscard]] static auto create_fish_comp(
        vk_context& vk, descriptor_container& descriptors, shader_container& shaders
    ) noexcept -> std::expected<compute_pipeline<1>, akr::error> {
        auto layout = vk.device()
                          .get_pipeline_layout_creator()
                          .add_layout(vk.empty_descriptor_set_layout())
                          .add_layout(descriptors.fish_comp().layout())
                          .get_push_constant_adder()
                          .size(sizeof(push_comp))
                          .stage_flags(hgn::shader_stage_flag_bits::compute)
                          .push()
                          .create();
        if (not layout) return akr::throw_runtime("Failed to create pipeline layout.");

        auto pipe = vk.device().create_compute_pipeline(*layout, shaders.fish_compute());
        if (not pipe) return akr::throw_runtime("Failed to create pipeline.");

        auto out = compute_pipeline<1>{std::move(*layout)};
        out.push(std::move(*pipe));
        return out;
    }

    [[nodiscard]] static auto create_fish_render(
        vk_context& vk, descriptor_container& descriptors, shader_container& shaders
    ) noexcept -> std::expected<graphics_pipeline<1>, akr::error> {
        auto layout = vk.device()
                          .get_pipeline_layout_creator()
                          .add_layout(descriptors.global().layout())
                          .add_layout(descriptors.fish_graphics().layout())
                          .create();
        if (not layout) return akr::throw_runtime("Failed to create pipeline layout.");

        auto pipe = vk.device()
                        .get_graphics_pipeline_creator()
                        .struct_size(sizeof(uv_vertex))
                        .get_attribute_pusher()
                        .location(0)
                        .offset(offsetof(uv_vertex, position))
                        .format(hgn::format::r32g32b32_sfloat)
                        .push()
                        .get_attribute_pusher()
                        .location(1)
                        .offset(offsetof(uv_vertex, normal))
                        .format(hgn::format::r32g32b32_sfloat)
                        .push()
                        .get_attribute_pusher()
                        .location(2)
                        .offset(offsetof(uv_vertex, uv))
                        .format(hgn::format::r32g32_sfloat)
                        .push()
                        .color_format(vk.image_format())
                        .depth_format(vk.depth_format())
                        .layout(*layout)
                        .shader(shaders.fish_vert(), hgn::shader_stage_flag_bits::vertex)
                        .shader(shaders.fish_frag(), hgn::shader_stage_flag_bits::fragment)
                        .create();
        if (not pipe) return akr::throw_runtime("Failed to create graphics pipeline.");

        auto out = graphics_pipeline<1>{std::move(*layout)};
        out.push(std::move(*pipe));
        return out;
    }

    [[nodiscard]] static auto create_standard_graphics(
        vk_context& vk, descriptor_container& descriptors, shader_container& shaders
    ) noexcept -> std::expected<graphics_pipeline<1>, akr::error> {
        auto layout = vk.device()
                          .get_pipeline_layout_creator()
                          .add_layout(descriptors.global().layout())
                          .get_push_constant_adder()
                          .size(sizeof(push_graphics))
                          .stage_flags(hgn::shader_stage_flag_bits::vertex)
                          .push()
                          .create();
        if (not layout) return akr::throw_runtime("Failed to create pipeline layout.");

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
                        .offset(offsetof(vertex, color))
                        .format(hgn::format::r8g8b8a8_unorm)
                        .push()
                        .color_format(vk.image_format())
                        .depth_format(vk.depth_format())
                        .layout(*layout)
                        .shader(shaders.standard_vert(), hgn::shader_stage_flag_bits::vertex)
                        .shader(shaders.std_frag(), hgn::shader_stage_flag_bits::fragment)
                        .create();
        if (not pipe) return akr::throw_runtime("Failed to create graphics pipeline.");

        auto out = graphics_pipeline<1>{std::move(*layout)};
        out.push(std::move(*pipe));
        return out;
    }

    compute_pipeline<1>  fish_comp_;
    graphics_pipeline<1> fish_graphics_;
    graphics_pipeline<1> std_graphics_;
};
}  // namespace use