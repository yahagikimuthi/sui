#pragma once

#include <array>
#include <expected>

#include <hgn/descriptor.hpp>
#include <hgn/rendering.hpp>
#include "akr/akr.hpp"
#include "hgn/enums.hpp"

#include "sui/vertex.hpp"
#include "use/shader/shader.hpp"
#include "use2/renderer/buffer.hpp"
#include "use2/renderer/descriptor_set.hpp"
#include "use2/vk.hpp"

namespace use {
class fish_renderer final {
  public:
    [[nodiscard]] static auto create(
        vk_context& ctx, shader_container& shaders, buffer_container& buffers
    ) noexcept -> std::expected<fish_renderer, akr::error> {
        auto shader_layout = ctx.device()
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

        auto set1 = ctx.descriptor_pool().get_descriptor_set(*shader_layout);
        auto set2 = ctx.descriptor_pool().get_descriptor_set(*shader_layout);

        set1->get_writer()
            .get_pusher()
            .binding(0)
            .type(hgn::descriptor_type::storage_buffer)
            .buffer(buffers.storage2())
            .push()
            .get_pusher()
            .binding(1)
            .type(hgn::descriptor_type::uniform_buffer)
            .buffer(buffers.uniform())
            .push()
            .write();

        set2->get_writer()
            .get_pusher()
            .binding(0)
            .type(hgn::descriptor_type::storage_buffer)
            .buffer(buffers.storage1())
            .push()
            .get_pusher()
            .binding(1)
            .type(hgn::descriptor_type::uniform_buffer)
            .buffer(buffers.uniform())
            .push()
            .write();

        auto layout =
            ctx.device().get_pipeline_layout_creator().add_layout(*shader_layout).create();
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
                        .shader(shaders.fish_vert(), hgn::shader_stage_flag_bits::vertex)
                        .shader(shaders.frag(), hgn::shader_stage_flag_bits::fragment)
                        .create();
        if (not pipe) return akr::throw_runtime("Failed to create graphics pipeline.");

        return fish_renderer{
            std::move(*shader_layout), {*set1, *set2}, std::move(*layout), std::move(*pipe)
        };
    }

  private:
    fish_renderer(
        hgn::descriptor_set_layout         storage_layouts,
        std::array<hgn::descriptor_set, 2> storage_sets,
        hgn::pipeline_layout               layout,
        hgn::graphics_pipeline             pipe
    ) noexcept
        : storage_sets_{std::move(storage_layouts)},
          layout_{std::move(layout)},
          pipe_{std::move(pipe)} {
        storage_sets_.push(storage_sets[0]);
        storage_sets_.push(storage_sets[1]);
    }

    descriptor_set<2>              storage_sets_;
    hgn::pipeline_layout           layout_;
    hgn::graphics_pipeline         pipe_;
    [[maybe_unused]] std::uint32_t ping_pong_{};
};
}  // namespace use