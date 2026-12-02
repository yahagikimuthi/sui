#pragma once

#include "hgn/enums.hpp"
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