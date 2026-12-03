#pragma once

#include <array>
#include <cassert>
#include <expected>

#include <akr/akr.hpp>
#include <hgn/device.hpp>
#include <hgn/enums.hpp>
#include <sui/sui.hpp>

#include "hgn/buffer.hpp"
#include "hgn/command.hpp"
#include "hgn/descriptor.hpp"
#include "hgn/descriptor_pool.hpp"
#include "hgn/image.hpp"
#include "hgn/rendering.hpp"
#include "sui/context.hpp"
#include "sui/detail/others.hpp"
#include "sui/vertex.hpp"

namespace use {
class pipeline final {
  public:
    [[nodiscard]] static auto create(
        sui::rendering_system& rs,
        hgn::buffer&           uniform,
        hgn::image_view&       depth,
        hgn::sampler&          sampler
    ) noexcept -> std::expected<pipeline, akr::error> {
        auto aligned_formats =
            std::array{
                hgn::format::d32_sfloat,
                hgn::format::d24_unorm_s8_uint,
                hgn::format::d32_sfloat_s8_uint
            } |
            std::views::filter([&](hgn::format fmt) noexcept -> bool {
                return rs.hard().physical().is_supporting_depth_format(fmt);
            });
        assert(not aligned_formats.empty());
        const auto fmt = aligned_formats.front();
        auto       depth_img =
            rs.hard()
                .allocator()
                .get_image_creator()
                .extent(rs.display().swapchain().width(), rs.display().swapchain().height())
                .format(fmt)
                .usage(hgn::image_usage_flag_bits::depth_stencil_attachment)
                .create();
        if (not depth_img) return akr::throw_runtime("Failed to create depth image.");

        auto depth_view = rs.hard()
                              .device()
                              .get_image_view_creator()
                              .image(*depth_img)
                              .aspect_mask(hgn::image_aspect_flag_bits::depth)
                              .format(fmt)
                              .create();
        if (not depth_view) return akr::throw_runtime("Failed to create depth image view");

        const auto vert_code = sui::detail::read_file("./include/use/shader/vert.spv");
        if (not vert_code) return akr::throw_logic("Failed to read vertex shader file.");
        auto vert = rs.hard().device().create_shader(*vert_code);
        if (not vert) return akr::throw_runtime("Failed to create vertex shader.");

        const auto frag_code = sui::detail::read_file("./include/use/shader/frag.spv");
        if (not frag_code) return akr::throw_logic("Failed to read fragment shader file.");
        auto frag = rs.hard().device().create_shader(*frag_code);
        if (not frag) return akr::throw_runtime("Failed to create vertex shader.");

        auto shader_layout =
            rs.hard()
                .device()
                .get_descriptor_set_layout_creator()
                .get_binding_pusher()
                .binding(0)
                .shader_stage(
                    hgn::shader_stage_flag_bits::vertex | hgn::shader_stage_flag_bits::fragment
                )
                .type(hgn::descriptor_type::uniform_buffer)
                .push()
                .get_binding_pusher()
                .binding(1)
                .shader_stage(hgn::shader_stage_flag_bits::fragment)
                .type(hgn::descriptor_type::combined_image_sampler)
                .push()
                .create();
        if (not shader_layout) return akr::throw_runtime("Failed to create shader layout.");

        auto pool = rs.hard().device().create_descriptor_pool(
            {hgn::descriptor_type::uniform_buffer, hgn::descriptor_type::combined_image_sampler}
        );
        if (not pool) return akr::throw_runtime("Failed to create descriptor pool.");

        auto set = pool->get_descriptor_set(*shader_layout);
        if (not set) return akr::throw_runtime("Failed to create descriptor set.");

        set->get_writer()
            .get_pusher()
            .binding(0)
            .buffer(uniform)
            .type(hgn::descriptor_type::uniform_buffer)
            .push()
            .get_pusher()
            .binding(1)
            .image(depth, sampler)
            .type(hgn::descriptor_type::combined_image_sampler)
            .push()
            .write();

        auto layout = rs.hard()
                          .device()
                          .get_pipeline_layout_creator()
                          .add_layout(*shader_layout)
                          .get_push_constant_adder()
                          .offset(0)
                          .stage_flags(hgn::shader_stage_flag_bits::vertex)
                          .size(sizeof(glm::mat4))
                          .push()
                          .create();
        if (not layout) return akr::throw_runtime("Failed to create pipeline layout.");

        auto pipe = rs.hard()
                        .device()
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
                        .layout(*layout)
                        .shader(*vert, hgn::shader_stage_flag_bits::vertex)
                        .shader(*frag, hgn::shader_stage_flag_bits::fragment)
                        .create();
        if (not pipe) return akr::throw_runtime("Failed to create pipeline.");

        return pipeline{
            std::move(*depth_img),
            std::move(*depth_view),
            std::move(*vert),
            std::move(*frag),
            std::move(*shader_layout),
            std::move(*pool),
            *set,
            std::move(*layout),
            std::move(*pipe)
        };
    }

    [[nodiscard]] auto recreate(sui::rendering_system& rs) noexcept -> bool {
        auto depth_img =
            rs.hard()
                .allocator()
                .get_image_creator()
                .extent(rs.display().swapchain().width(), rs.display().swapchain().height())
                .format(depth_img_.format())
                .usage(hgn::image_usage_flag_bits::depth_stencil_attachment)
                .create();
        if (not depth_img) return akr::fail("Failed to create depth image.");

        auto depth_view = rs.hard()
                              .device()
                              .get_image_view_creator()
                              .image(*depth_img)
                              .aspect_mask(hgn::image_aspect_flag_bits::depth)
                              .format(depth_view_.format())
                              .create();
        if (not depth_view) return akr::fail("Failed to create depth image view");

        return true;
    }

    void begin_barrier(sui::rendering_system& rs) noexcept {
        rs.command()
            .buffer()
            .get_image_memory_barrier_executor()
            .image(rs.display().get_image(rs.display().current_image_index()))
            .aspect_mask(hgn::image_aspect_flag_bits::color)
            .layout(hgn::image_layout::undefined, hgn::image_layout::color_attachment_optimal)
            .barrier();

        rs.command()
            .buffer()
            .get_image_memory_barrier_executor()
            .image(depth_img_)
            .aspect_mask(hgn::image_aspect_flag_bits::depth)
            .layout(hgn::image_layout::undefined, hgn::image_layout::depth_attachment_optimal)
            .barrier();
    }

    void end_barrier(sui::rendering_system& rs) noexcept {
        rs.command()
            .buffer()
            .get_image_memory_barrier_executor()
            .image(rs.display().get_image(rs.display().current_image_index()))
            .aspect_mask(hgn::image_aspect_flag_bits::color)
            .layout(hgn::image_layout::color_attachment_optimal, hgn::image_layout::present_src_khr)
            .barrier();

        rs.command()
            .buffer()
            .get_image_memory_barrier_executor()
            .image(depth_img_)
            .aspect_mask(hgn::image_aspect_flag_bits::depth)
            .layout(
                hgn::image_layout::depth_attachment_optimal,
                hgn::image_layout::shader_read_only_optimal
            )
            .barrier();
    }

    void bind(hgn::command_buffer& cmd) noexcept {
        cmd.bind_pipeline(pipe_);
        cmd.bind_descriptor_set(layout_, set_);
    }

    [[nodiscard]] auto depth_view() noexcept -> hgn::image_view& { return depth_view_; }

  private:
    pipeline(
        hgn::image                 depth_img,
        hgn::image_view            depth_view,
        hgn::shader_module         vert,
        hgn::shader_module         frag,
        hgn::descriptor_set_layout shader_layout,
        hgn::descriptor_pool       pool,
        hgn::descriptor_set        set,
        hgn::pipeline_layout       layout,
        hgn::graphics_pipeline     pipe
    ) noexcept
        : depth_img_{std::move(depth_img)},
          depth_view_{std::move(depth_view)},
          vertex_{std::move(vert)},
          fragment_{std::move(frag)},
          shader_layout_{std::move(shader_layout)},
          pool_{std::move(pool)},
          set_{set},
          layout_{std::move(layout)},
          pipe_{std::move(pipe)} {}

    hgn::image                 depth_img_;
    hgn::image_view            depth_view_;
    hgn::shader_module         vertex_;
    hgn::shader_module         fragment_;
    hgn::descriptor_set_layout shader_layout_;
    hgn::descriptor_pool       pool_;
    hgn::descriptor_set        set_;
    hgn::pipeline_layout       layout_;
    hgn::graphics_pipeline     pipe_;
};
}  // namespace use