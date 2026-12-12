#pragma once

#include <expected>
#include <utility>

#include <hgn/descriptor.hpp>
#include "akr/akr.hpp"
#include "hgn/enums.hpp"
#include "hgn/rendering.hpp"
#include "sui/context.hpp"
#include "sui/vertex.hpp"
#include "use/structs.hpp"

namespace use {
class standard_renderer final {
  public:
    [[nodiscard]] static auto create(
        sui::rendering_system& rs,
        hgn::shader_module&    vert,
        hgn::shader_module&    frag,
        const hgn::format      depth_fmt
    ) noexcept -> std::expected<standard_renderer, akr::error> {
        auto shader_layout = rs.device()
                                 .get_descriptor_set_layout_creator()
                                 .get_binding_pusher()
                                 .binding(0)
                                 .shader_stage(hgn::shader_stage_flag_bits::vertex)
                                 .type(hgn::descriptor_type::uniform_buffer)
                                 .push()
                                 .create();
        if (not shader_layout) return akr::throw_runtime("Failed to create descriptor set layout.");

        auto set = rs.descriptor_pool().get_descriptor_set(*shader_layout);
        if (not set) return akr::throw_runtime("Failed to get descriptor set.");

        auto layout = rs.device()
                          .get_pipeline_layout_creator()
                          .add_layout(*shader_layout)
                          .get_push_constant_adder()
                          .size(sizeof(push_constant))
                          .stage_flags(hgn::shader_stage_flag_bits::vertex)
                          .push()
                          .create();
        if (not layout) return akr::throw_runtime("Failed to create pipeline layout.");

        auto pipe = rs.device()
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
                        .color_attachment(rs.display().swapchain().image_format())
                        .depth_attachment(depth_fmt)
                        .layout(*layout)
                        .shader(vert, hgn::shader_stage_flag_bits::vertex)
                        .shader(frag, hgn::shader_stage_flag_bits::fragment)
                        .create();
        if (not pipe) return akr::throw_runtime("Failed to create pipeline.");

        return standard_renderer{
            std::move(*shader_layout), *set, std::move(*layout), std::move(*pipe)
        };
    }

  private:
    standard_renderer(
        hgn::descriptor_set_layout shader_layout,
        hgn::descriptor_set        set,
        hgn::pipeline_layout       layout,
        hgn::graphics_pipeline     pipe
    ) noexcept
        : shader_layout_{std::move(shader_layout)},
          set_{set},
          layout_{std::move(layout)},
          pipe_{std::move(pipe)} {}

    hgn::descriptor_set_layout shader_layout_;
    hgn::descriptor_set        set_;
    hgn::pipeline_layout       layout_;
    hgn::graphics_pipeline     pipe_;
};
}  // namespace use