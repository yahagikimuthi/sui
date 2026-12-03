#pragma once

#include <expected>

#include "akr/akr.hpp"
#include "hgn/buffer.hpp"
#include "hgn/command.hpp"
#include "hgn/descriptor.hpp"
#include "hgn/descriptor_pool.hpp"
#include "hgn/enums.hpp"
#include "hgn/image.hpp"
#include "hgn/rendering.hpp"
#include "sui/context.hpp"
#include "sui/detail/others.hpp"

namespace use {
class shadow final {
  public:
    [[nodiscard]] static auto create(sui::rendering_system& rs, hgn::buffer& uniform) noexcept
        -> std::expected<shadow, akr::error> {
        auto& dev = rs.hard().device();
        auto  aligned_formats =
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

        auto depth_img =
            rs.hard()
                .allocator()
                .get_image_creator()
                .extent(rs.display().swapchain().width(), rs.display().swapchain().height())
                .format(fmt)
                .usage(hgn::image_usage_flag_bits::depth_stencil_attachment)
                .create();
        if (not depth_img) return akr::throw_runtime("Failed to create depth image.");

        auto depth_view = dev.get_image_view_creator()
                              .image(*depth_img)
                              .aspect_mask(hgn::image_aspect_flag_bits::depth)
                              .format(fmt)
                              .create();
        if (not depth_view) return akr::throw_runtime("Failed to create depth view.");

        auto sampler = dev.create_sampler();
        if (not sampler) return akr::throw_runtime("Failed to create sampler.");

        const auto vert_code = sui::detail::read_file("../include/use/shader/shadow.spv");
        if (not vert_code) return akr::throw_logic("Failed to read shadow shader file.");
        auto vert = dev.create_shader(*vert_code);
        if (not vert) return akr::throw_runtime("Failed to create shadow shader.");

        auto shader_layout = dev.get_descriptor_set_layout_creator()
                                 .get_binding_pusher()
                                 .binding(0)
                                 .shader_stage(hgn::shader_stage_flag_bits::vertex)
                                 .type(hgn::descriptor_type::uniform_buffer)
                                 .push()
                                 .create();
        if (not shader_layout) return akr::throw_runtime("Failed to create descriptor set layout.");

        auto pool = dev.create_descriptor_pool({hgn::descriptor_type::uniform_buffer});
        if (not pool) return akr::throw_runtime("Failed to create descriptor pool.");

        auto set = pool->get_descriptor_set(*shader_layout);
        if (not set) return akr::throw_runtime("Failed to get descriptor set.");
        set->get_writer()
            .get_pusher()
            .binding(0)
            .buffer(uniform)
            .type(hgn::descriptor_type::uniform_buffer)
            .push()
            .write();

        auto layout = dev.get_pipeline_layout_creator().add_layout(*shader_layout).create();
        if (not layout) return akr::throw_runtime("Failed to create pipeline layout.");

        auto pipe = dev.get_graphics_pipeline_creator()
                        .vertex_binding(sizeof(glm::vec3))
                        .get_vertex_attribute_pusher()
                        .location(0)
                        .offset(0)
                        .format(hgn::format::r32g32b32_sfloat)
                        .push()
                        .depth_attachment(fmt)
                        .layout(*layout)
                        .shader(*vert, hgn::shader_stage_flag_bits::vertex)
                        .create();
        if (not pipe) return akr::throw_runtime("Failed to create pipeline.");

        return shadow{
            std::move(*depth_img),
            std::move(*depth_view),
            std::move(*sampler),
            std::move(*vert),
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
        if (not depth_view) return akr::fail("Failed to create depth view.");

        return true;
    }

    void begin_barrier(hgn::command_buffer& cmd) noexcept {
        cmd.get_image_memory_barrier_executor()
            .image(depth_img_)
            .aspect_mask(hgn::image_aspect_flag_bits::depth)
            .layout(hgn::image_layout::undefined, hgn::image_layout::depth_attachment_optimal)
            .barrier();
    }

    void end_barrier(hgn::command_buffer& cmd) noexcept {
        cmd.get_image_memory_barrier_executor()
            .image(depth_img_)
            .aspect_mask(hgn::image_aspect_flag_bits::depth)
            .layout(
                hgn::image_layout::depth_attachment_optimal,
                hgn::image_layout::shader_read_only_optimal
            )
            .barrier();
    }

    [[nodiscard]] auto depth_view() noexcept -> hgn::image_view& { return depth_view_; }

    [[nodiscard]] auto sampler() noexcept -> hgn::sampler& { return sampler_; }

    void bind(hgn::command_buffer& cmd) noexcept {
        cmd.bind_pipeline(pipe_);
        cmd.bind_descriptor_set(layout_, set_);
    }

  private:
    shadow(
        hgn::image                 depth_img,
        hgn::image_view            depth_view,
        hgn::sampler               sampler,
        hgn::shader_module         vertex,
        hgn::descriptor_set_layout shader_layout,
        hgn::descriptor_pool       pool,
        hgn::descriptor_set        set,
        hgn::pipeline_layout       layout,
        hgn::graphics_pipeline     pipe
    ) noexcept
        : depth_img_{std::move(depth_img)},
          depth_view_{std::move(depth_view)},
          sampler_{std::move(sampler)},
          vertex_{std::move(vertex)},
          shader_layout_{std::move(shader_layout)},
          pool_{std::move(pool)},
          set_{set},
          layout_{std::move(layout)},
          pipe_{std::move(pipe)} {}

    hgn::image                 depth_img_;
    hgn::image_view            depth_view_;
    hgn::sampler               sampler_;
    hgn::shader_module         vertex_;
    hgn::descriptor_set_layout shader_layout_;
    hgn::descriptor_pool       pool_;
    hgn::descriptor_set        set_;
    hgn::pipeline_layout       layout_;
    hgn::graphics_pipeline     pipe_;
};
}  // namespace use