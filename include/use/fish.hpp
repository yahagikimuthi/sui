#pragma once

#include <expected>

#include <akr/akr.hpp>
#include <utility>
#include "hgn/buffer.hpp"
#include "hgn/command.hpp"
#include "hgn/descriptor.hpp"
#include "hgn/descriptor_pool.hpp"
#include "hgn/enums.hpp"
#include "hgn/rendering.hpp"
#include "sui/context.hpp"
#include "sui/detail/others.hpp"
#include "sui/vertex.hpp"

namespace use {
class fish_pipeline final {
  public:
    [[nodiscard]] static auto create(
        sui::rendering_system& rs,
        hgn::buffer&           uniform,
        hgn::buffer&           first_storage,
        hgn::buffer&           second_storage,
        const hgn::format      depth_fmt
    ) noexcept -> std::expected<fish_pipeline, akr::error> {
        auto& dev = rs.hard().device();

        const auto vert_code = sui::detail::read_file("../include/use/shader/fish.spv");
        if (not vert_code) return akr::throw_logic("Failed to read vertex shader file.");
        auto vert = dev.create_shader(*vert_code);
        if (not vert) return akr::throw_runtime("Failed to create vertex shader module.");

        const auto frag_code = sui::detail::read_file("../include/use/shader/frag.spv");
        if (not frag_code) return akr::throw_logic("Failed to read fragment shader file.");
        auto frag = dev.create_shader(*vert_code);
        if (not frag) return akr::throw_runtime("Failed to create fragment shader module.");

        auto shader_layout = dev.get_descriptor_set_layout_creator()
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

        auto pool = dev.create_descriptor_pool(
            {hgn::descriptor_type::storage_buffer, hgn::descriptor_type::uniform_buffer}
        );
        if (not pool) return akr::throw_runtime("Failed to create descriptor pool.");

        auto first_set = pool->get_descriptor_set(*shader_layout);
        if (not first_set) return akr::throw_runtime("Failed to get descriptor set.");

        first_set->get_writer()
            .get_pusher()
            .binding(0)
            .buffer(first_storage)
            .type(hgn::descriptor_type::storage_buffer)
            .push()
            .get_pusher()
            .binding(1)
            .buffer(uniform)
            .type(hgn::descriptor_type::uniform_buffer)
            .push()
            .write();

        auto second_set = pool->get_descriptor_set(*shader_layout);
        if (not second_set) return akr::throw_runtime("Failed to get descriptor set.");

        second_set->get_writer()
            .get_pusher()
            .binding(0)
            .buffer(second_storage)
            .type(hgn::descriptor_type::storage_buffer)
            .push()
            .get_pusher()
            .binding(1)
            .buffer(uniform)
            .type(hgn::descriptor_type::uniform_buffer)
            .push()
            .write();

        auto layout = dev.get_pipeline_layout_creator().add_layout(*shader_layout).create();
        if (not layout) return akr::throw_runtime("Failed to create pipeline layout.");

        auto pipe = dev.get_graphics_pipeline_creator()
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
                        .shader(*vert, hgn::shader_stage_flag_bits::vertex)
                        .shader(*frag, hgn::shader_stage_flag_bits::fragment)
                        .create();
        if (not pipe) return akr::throw_runtime("Failed to create graphics pipeline.");

        return fish_pipeline{
            std::move(*vert),
            std::move(*frag),
            std::move(*shader_layout),
            std::move(*pool),
            *first_set,
            *second_set,
            std::move(*layout),
            std::move(*pipe)
        };
    }

    void bind(hgn::command_buffer& cmd) noexcept {
        cmd.bind_pipeline(pipe_);
        if (use_first_set_) {
            cmd.bind_descriptor_set(layout_, first_set_, hgn::pipeline_bind_point::graphics);
        } else {
            cmd.bind_descriptor_set(layout_, second_set_, hgn::pipeline_bind_point::graphics);
        }
    }

  private:
    fish_pipeline(
        hgn::shader_module         vert,
        hgn::shader_module         frag,
        hgn::descriptor_set_layout shader_layout,
        hgn::descriptor_pool       pool,
        hgn::descriptor_set        first_set,
        hgn::descriptor_set        second_set,
        hgn::pipeline_layout       layout,
        hgn::graphics_pipeline     pipe
    ) noexcept
        : vert_{std::move(vert)},
          frag_{std::move(frag)},
          shader_layout_{std::move(shader_layout)},
          pool_{std::move(pool)},
          first_set_{first_set},
          second_set_{second_set},
          layout_{std::move(layout)},
          pipe_{std::move(pipe)} {}

    hgn::shader_module         vert_;
    hgn::shader_module         frag_;
    hgn::descriptor_set_layout shader_layout_;
    hgn::descriptor_pool       pool_;
    hgn::descriptor_set        first_set_;
    hgn::descriptor_set        second_set_;
    hgn::pipeline_layout       layout_;
    hgn::graphics_pipeline     pipe_;
    bool                       use_first_set_{true};
};
}  // namespace use