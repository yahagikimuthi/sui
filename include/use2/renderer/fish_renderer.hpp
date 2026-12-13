#pragma once

#include <expected>

#include <hgn/descriptor.hpp>
#include <hgn/rendering.hpp>
#include "akr/akr.hpp"
#include "hgn/enums.hpp"

#include "sui/vertex.hpp"
#include "use/shader/macro.h"
#include "use/shader/shader.hpp"
#include "use2/renderer/buffer.hpp"
#include "use2/renderer/descriptor.hpp"
#include "use2/renderer/descriptors.hpp"
#include "use2/vk.hpp"

namespace use {
class fish_renderer final {
  public:
    [[nodiscard]] static auto create(
        vk_context& ctx, shader_container& shaders, descriptor_container& descriptors
    ) noexcept -> std::expected<fish_renderer, akr::error> {
        auto layout = ctx.device()
                          .get_pipeline_layout_creator()
                          .add_layout(descriptors.camera().layout())
                          .add_layout(descriptors.fish().layout())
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
                        .shader(shaders.fish_vert(), hgn::shader_stage_flag_bits::vertex)
                        .shader(shaders.frag(), hgn::shader_stage_flag_bits::fragment)
                        .create();
        if (not pipe) return akr::throw_runtime("Failed to create graphics pipeline.");

        return fish_renderer{std::move(*layout), std::move(*pipe)};
    }

  private:
    fish_renderer(hgn::pipeline_layout layout, hgn::graphics_pipeline pipe) noexcept
        : layout_{std::move(layout)}, pipe_{std::move(pipe)} {}

    hgn::pipeline_layout           layout_;
    hgn::graphics_pipeline         pipe_;
    [[maybe_unused]] std::uint32_t ping_pong_{};
};
}  // namespace use