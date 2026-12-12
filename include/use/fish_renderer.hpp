#pragma once

#include <array>
#include <expected>

#include <hgn/descriptor.hpp>
#include <hgn/rendering.hpp>
#include "akr/akr.hpp"
#include "hgn/buffer.hpp"
#include "hgn/enums.hpp"

#include "sui/context.hpp"
#include "sui/vertex.hpp"

namespace use {
class fish_renderer final {
  public:
    [[nodiscard]] static auto create(
        sui::rendering_system&      rs,
        hgn::shader_module          vert,
        hgn::shader_module          frag,
        hgn::buffer&                uniform,
        std::array<hgn::buffer, 2>& buffers,
        const hgn::format           depth_fmt
    ) noexcept -> std::expected<fish_renderer, akr::error> {
        auto shader_layout = rs.device()
                                 .get_descriptor_set_layout_creator()
                                 .get_binding_pusher()
                                 .binding(0)
                                 .shader_stage(hgn::shader_stage_flag_bits::vertex)
                                 .type(hgn::descriptor_type::storage_buffer)
                                 .push()
                                 .get_binding_pusher()
                                 .binding(1)
                                 .shader_stage(hgn::shader_stage_flag_bits::vertex)
                                 .type(hgn::descriptor_type::uniform_buffer)
                                 .push()
                                 .create();
        if (not shader_layout) return akr::throw_runtime("Failed to create descriptor set layout.");

        auto set1 = rs.descriptor_pool().get_descriptor_set(*shader_layout);
        auto set2 = rs.descriptor_pool().get_descriptor_set(*shader_layout);

        set1->get_writer()
            .get_pusher()
            .binding(0)
            .type(hgn::descriptor_type::storage_buffer)
            .buffer(buffers[1])
            .push()
            .get_pusher()
            .binding(1)
            .type(hgn::descriptor_type::uniform_buffer)
            .buffer(uniform)
            .push()
            .write();

        set2->get_writer()
            .get_pusher()
            .binding(0)
            .type(hgn::descriptor_type::storage_buffer)
            .buffer(buffers[0])
            .push()
            .get_pusher()
            .binding(1)
            .type(hgn::descriptor_type::uniform_buffer)
            .buffer(buffers[1])
            .push()
            .write();

        auto layout = rs.device().get_pipeline_layout_creator().add_layout(*shader_layout).create();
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
        if (not pipe) return akr::throw_runtime("Failed to create graphics pipeline.");

        return fish_renderer{
            std::move(*shader_layout), {*set1, *set2}, std::move(*layout), std::move(*pipe)
        };
    }

  private:
    fish_renderer(
        hgn::descriptor_set_layout         shader_layout,
        std::array<hgn::descriptor_set, 2> sets,
        hgn::pipeline_layout               layout,
        hgn::graphics_pipeline             pipe
    ) noexcept
        : shader_layout_{std::move(shader_layout)},
          sets_{sets},
          layout_{std::move(layout)},
          pipe_{std::move(pipe)} {}

    hgn::descriptor_set_layout         shader_layout_;
    std::array<hgn::descriptor_set, 2> sets_;
    hgn::pipeline_layout               layout_;
    hgn::graphics_pipeline             pipe_;
    [[maybe_unused]] std::uint32_t     ping_pong_{};
};
}  // namespace use