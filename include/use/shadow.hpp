#pragma once

#include <expected>

#include "akr/akr.hpp"
#include "hgn/enums.hpp"
#include "hgn/image.hpp"
#include "hgn/rendering.hpp"
#include "sui/context.hpp"
#include "sui/detail/others.hpp"
#include "sui/info.hpp"
#include "sui/sui.hpp"
#include "sui/vec.hpp"
#include "use/structs.hpp"

[[nodiscard]] inline auto create_shadow(sui::engine& engine, sui::buffer uniform) noexcept
    -> shadow {
    auto img = *engine.create_depth_buffer();

    auto sampler = *engine.create_sampler();

    auto shader =
        *engine.create_shader(*sui::detail::read_file("../include/sui/detail/shader/shadow.spv"));

    auto shader_layout = *engine.create_shader_layout({sui::shader_layout_binding{
        .binding      = 0,
        .type         = hgn::descriptor_type::uniform_buffer,
        .shader_stage = hgn::shader_stage_flag_bits::vertex
    }});

    auto pool           = *engine.create_descriptor_pool({hgn::descriptor_type::uniform_buffer});
    auto layout_info    = sui::pipeline_layout_create_info{};
    layout_info.layouts = {shader_layout};
    auto pipe_layout    = *engine.create_pipeline_layout(layout_info);

    auto set        = *engine.get_descriptor_set(pool, shader_layout);
    auto write_info = sui::descriptor_set_update_info{};
    write_info.set  = set;
    write_info.writes.emplace_back(sui::descriptor_set_write_info{
        .binding = 0, .buffer = uniform, .type = hgn::descriptor_type::uniform_buffer
    });
    engine.update_descriptor_set(write_info);

    auto pipe_info               = sui::graphics_pipeline_create_info{};
    pipe_info.vertex_attributes  = {sui::vertex_attribute_info{
         .location = 0, .offset = 0, .format = hgn::format::r32g32b32_sfloat
    }};
    pipe_info.vertex_struct_size = sizeof(sui::vec3);
    pipe_info.layout             = pipe_layout;
    pipe_info.shaders.emplace_back(shader, hgn::shader_stage_flag_bits::vertex);

    auto pipe = *engine.create_graphics_pipeline(pipe_info);

    return shadow{
        .shader          = shader,
        .shader_layout   = shader_layout,
        .pipeline_layout = pipe_layout,
        .pool            = pool,
        .set             = set,
        .pipe            = pipe,
        .depth           = img,
        .sampler         = sampler
    };
}

namespace use {
class shadow final {
  public:
    [[nodiscard]] static auto create(sui::rendering_system& rs
    ) noexcept -> std::expected<shadow, akr::error> {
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

        auto depth_img =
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
        if (not depth_view) return akr::throw_runtime("Failed to create depth view.");

        auto sampler = rs.hard().device().create_sampler();
        if (not sampler) return akr::throw_runtime("Failed to create sampler.");

        const auto vert_code = sui::detail::read_file("../include/use/shader/shadow.spv");
        if (not vert_code) return akr::throw_logic("Failed to read shadow shader file.");
        auto vert = rs.hard().device().create_shader(*vert_code);
        if (not vert) return akr::throw_runtime("Failed to create shadow shader.");

        auto layout = rs.hard()
                          .device()
                          .get_pipeline_layout_creator()
                          .get_push_constant_adder()
                          .size(sizeof(glm::mat4))
                          .offset(0)
                          .stage_flags(hgn::shader_stage_flag_bits::vertex)
                          .push()
                          .create();
        if (not layout) return akr::throw_runtime("Failed to create pipeline layout.");

        auto pipe = rs.hard()
                        .device()
                        .get_graphics_pipeline_creator()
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
            std::move(*layout),
            std::move(*pipe)
        };
    }

  private:
    shadow(
        hgn::image             depth_img,
        hgn::image_view        depth_view,
        hgn::sampler           sampler,
        hgn::shader_module     vertex,
        hgn::pipeline_layout   layout,
        hgn::graphics_pipeline pipe
    ) noexcept
        : depth_img_{std::move(depth_img)},
          depth_view_{std::move(depth_view)},
          sampler_{std::move(sampler)},
          vertex_{std::move(vertex)},
          layout_{std::move(layout)},
          pipe_{std::move(pipe)} {}

    hgn::image             depth_img_;
    hgn::image_view        depth_view_;
    hgn::sampler           sampler_;
    hgn::shader_module     vertex_;
    hgn::pipeline_layout   layout_;
    hgn::graphics_pipeline pipe_;
};
}  // namespace use