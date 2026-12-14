#pragma once

#include <expected>

#include <hgn/descriptor.hpp>
#include <hgn/rendering.hpp>
#include "akr/akr.hpp"
#include "hgn/buffer.hpp"
#include "hgn/command.hpp"
#include "hgn/compute.hpp"
#include "hgn/enums.hpp"

#include "sui/vertex.hpp"
#include "use/mesh.hpp"
#include "use/renderer/buffer.hpp"
#include "use/renderer/descriptor.hpp"
#include "use/shader/macro.h"
#include "use/shader/shader.hpp"
#include "use/structs.hpp"
#include "use/vk.hpp"

namespace use {
class fish_renderer final {
  public:
    [[nodiscard]] static auto create(
        vk_context&                 vk,
        shader_container&           shaders,
        buffer_container&           buffers,
        hgn::descriptor_set_layout& global_desc_layout
    ) noexcept -> std::expected<fish_renderer, akr::error> {
        auto fish_desc_layout =
            vk.device()
                .get_descriptor_set_layout_creator()
                .get_binding_pusher()
                .binding(MATERIAL_BINDING_FISH_IN)
                .shader_stage(
                    hgn::shader_stage_flag_bits::compute | hgn::shader_stage_flag_bits::vertex
                )
                .type(hgn::descriptor_type::storage_buffer)
                .push()
                .get_binding_pusher()
                .binding(MATERIAL_BINDING_FISH_OUT)
                .shader_stage(
                    hgn::shader_stage_flag_bits::compute | hgn::shader_stage_flag_bits::vertex
                )
                .type(hgn::descriptor_type::storage_buffer)
                .push()
                .create();
        if (not fish_desc_layout)
            return akr::throw_runtime("Failed to create descriptor set layout.");

        auto desc = descriptor<2>{std::move(*fish_desc_layout)};

        auto set1 = vk.descriptor_pool().get_descriptor_set(desc.layout());
        auto set2 = vk.descriptor_pool().get_descriptor_set(desc.layout());
        if (not set1 or not set2) return akr::throw_runtime("Failed to get descriptor set.");

        set1->get_writer()
            .get_pusher()
            .binding(MATERIAL_BINDING_FISH_IN)
            .buffer(buffers.storage(0))
            .type(hgn::descriptor_type::storage_buffer)
            .push()
            .get_pusher()
            .binding(MATERIAL_BINDING_FISH_OUT)
            .buffer(buffers.storage(1))
            .type(hgn::descriptor_type::storage_buffer)
            .push()
            .write();

        set2->get_writer()
            .get_pusher()
            .binding(MATERIAL_BINDING_FISH_IN)
            .buffer(buffers.storage(1))
            .type(hgn::descriptor_type::storage_buffer)
            .push()
            .get_pusher()
            .binding(MATERIAL_BINDING_FISH_OUT)
            .buffer(buffers.storage(0))
            .type(hgn::descriptor_type::storage_buffer)
            .push()
            .write();

        desc.push(*set1);
        desc.push(*set2);

        auto comp_layout = vk.device()
                               .get_pipeline_layout_creator()
                               .add_layout(vk.empty_descriptor_set_layout())
                               .add_layout(desc.layout())
                               .get_push_constant_adder()
                               .size(sizeof(push_constant_comp))
                               .stage_flags(hgn::shader_stage_flag_bits::compute)
                               .push()
                               .create();
        if (not comp_layout) return akr::throw_runtime("Failed to create compute pipeline layout.");

        auto comp_pipe = vk.device().create_compute_pipeline(*comp_layout, shaders.compute());
        if (not comp_pipe) return akr::throw_runtime("Failed to create compute pipeline.");

        auto graphics_layout = vk.device()
                                   .get_pipeline_layout_creator()
                                   .add_layout(global_desc_layout)
                                   .add_layout(desc.layout())
                                   .create();
        if (not graphics_layout) return akr::throw_runtime("Failed to create pipeline layout.");

        auto graphics_pipe = vk.device()
                                 .get_graphics_pipeline_creator()
                                 .struct_size(sizeof(sui::vertex))
                                 .get_attribute_pusher()
                                 .location(0)
                                 .offset(offsetof(sui::vertex, position))
                                 .format(hgn::format::r32g32b32_sfloat)
                                 .push()
                                 .get_attribute_pusher()
                                 .location(1)
                                 .offset(offsetof(sui::vertex, normal))
                                 .format(hgn::format::r32g32b32_sfloat)
                                 .push()
                                 .get_attribute_pusher()
                                 .location(2)
                                 .offset(offsetof(sui::vertex, color))
                                 .format(hgn::format::r8g8b8a8_unorm)
                                 .push()
                                 .color_format(vk.image_format())
                                 .depth_format(vk.depth_format())
                                 .layout(*graphics_layout)
                                 .shader(shaders.fish_vert(), hgn::shader_stage_flag_bits::vertex)
                                 .shader(shaders.frag(), hgn::shader_stage_flag_bits::fragment)
                                 .create();
        if (not graphics_pipe) return akr::throw_runtime("Failed to create graphics pipeline.");

        return fish_renderer{
            std::move(desc),
            std::move(*comp_layout),
            std::move(*comp_pipe),
            std::move(*graphics_layout),
            std::move(*graphics_pipe)
        };
    }

    void compute(hgn::command_buffer& cmd, const float delta) noexcept {
        cmd.bind_descriptor_set(
            comp_layout_, fish_desc_.get(ping_pong_), hgn::pipeline_bind_point::compute
        );
        cmd.bind_pipeline(comp_pipe_);
        const auto push = push_constant_comp{.size = 1000, .delta_time = delta};
        cmd.push_constants(comp_layout_, hgn::shader_stage_flag_bits::compute, push);
        cmd.dispatch((1000 + 255) / 256, 1, 1);
    }

    void render_should_first(
        hgn::command_buffer&         cmd,
        buffer_container&            buffers,
        hgn::descriptor_set&         global_desc,
        const uniform_buffer_object& global_ubo
    ) noexcept {
        cmd.bind_descriptor_set(graphics_layout_, global_desc, hgn::pipeline_bind_point::graphics);
        buffers.uniform().cpy(global_ubo);

        cmd.bind_pipeline(graphics_pipe_);

        buffers.vertex().cpy(fish_.vertices.get());
        buffers.index().cpy(fish_.indices);
        cmd.draw_indexed(static_cast<std::uint32_t>(fish_.indices.size()), 1000, 0, 0, 0);

        ping_pong_ = (ping_pong_ + 1) % 2;
    }

  private:
    fish_renderer(
        descriptor<2>          fish_desc,
        hgn::pipeline_layout   comp_layout,
        hgn::compute_pipeline  comp_pipe,
        hgn::pipeline_layout   graphics_layout,
        hgn::graphics_pipeline graphics_pipe
    ) noexcept
        : fish_desc_{std::move(fish_desc)},
          comp_layout_{std::move(comp_layout)},
          comp_pipe_{std::move(comp_pipe)},
          graphics_layout_{std::move(graphics_layout)},
          graphics_pipe_{std::move(graphics_pipe)} {}

    descriptor<2>          fish_desc_;
    hgn::pipeline_layout   comp_layout_;
    hgn::compute_pipeline  comp_pipe_;
    hgn::pipeline_layout   graphics_layout_;
    hgn::graphics_pipeline graphics_pipe_;
    mesh                   fish_;
    std::uint32_t          ping_pong_{};
};
}  // namespace use