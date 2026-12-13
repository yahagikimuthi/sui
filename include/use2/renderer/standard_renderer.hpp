#pragma once

#include <expected>
#include <utility>

#include <hgn/descriptor.hpp>
#include "akr/akr.hpp"
#include "hgn/enums.hpp"
#include "hgn/rendering.hpp"
#include "sui/vertex.hpp"
#include "use/shader/shader.hpp"
#include "use2/structs.hpp"
#include "use2/vk.hpp"

namespace use {
class standard_renderer final {
  public:
    [[nodiscard]] static auto create(
        vk_context& ctx, shader_container& shaders, hgn::descriptor_set_layout& camera_layout
    ) noexcept -> std::expected<standard_renderer, akr::error> {
        auto layout = ctx.device()
                          .get_pipeline_layout_creator()
                          .add_layout(camera_layout)
                          .get_push_constant_adder()
                          .size(sizeof(push_constant))
                          .stage_flags(hgn::shader_stage_flag_bits::vertex)
                          .push()
                          .create();
        if (not layout) return akr::throw_runtime("Failed to create pipeline layout.");

        auto pipe = ctx.device()
                        .get_graphics_pipeline_creator()
                        .vertex_binding(sizeof(sui::vertex))
                        .get_vertex_attribute_pusher()
                        .location(0)
                        .offset(offsetof(sui::vertex, position))
                        .format(hgn::format::r32g32b32_sfloat)
                        .push()
                        .get_vertex_attribute_pusher()
                        .location(1)
                        .offset(offsetof(sui::vertex, normal))
                        .format(hgn::format::r32g32b32_sfloat)
                        .push()
                        .get_vertex_attribute_pusher()
                        .location(2)
                        .offset(offsetof(sui::vertex, color))
                        .format(hgn::format::r8g8b8a8_unorm)
                        .push()
                        .color_attachment(ctx.image_format())
                        .depth_attachment(ctx.depth_format())
                        .layout(*layout)
                        .shader(shaders.standard_vert(), hgn::shader_stage_flag_bits::vertex)
                        .shader(shaders.frag(), hgn::shader_stage_flag_bits::fragment)
                        .create();
        if (not pipe) return akr::throw_runtime("Failed to create pipeline.");

        return standard_renderer{std::move(*layout), std::move(*pipe)};
    }

  private:
    standard_renderer(hgn::pipeline_layout layout, hgn::graphics_pipeline pipe) noexcept
        : layout_{std::move(layout)}, pipe_{std::move(pipe)} {}

    hgn::pipeline_layout   layout_;
    hgn::graphics_pipeline pipe_;
};
}  // namespace use