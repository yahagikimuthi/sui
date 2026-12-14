#pragma once

#include <cstddef>
#include <expected>
#include <utility>

#include <hgn/descriptor.hpp>
#include "akr/akr.hpp"
#include "hgn/command.hpp"
#include "hgn/enums.hpp"
#include "hgn/rendering.hpp"
#include "sui/vertex.hpp"
#include "use/mesh.hpp"
#include "use/renderer/buffer.hpp"
#include "use/shader/shader.hpp"
#include "use/structs.hpp"
#include "use/vk.hpp"

namespace use {
class standard_renderer final {
  public:
    [[nodiscard]] static auto create(
        vk_context& ctx, shader_container& shaders, hgn::descriptor_set_layout& global_layout
    ) noexcept -> std::expected<standard_renderer, akr::error> {
        auto layout = ctx.device()
                          .get_pipeline_layout_creator()
                          .add_layout(global_layout)
                          .get_push_constant_adder()
                          .size(sizeof(push_constant))
                          .stage_flags(hgn::shader_stage_flag_bits::vertex)
                          .push()
                          .create();
        if (not layout) return akr::throw_runtime("Failed to create pipeline layout.");

        auto pipe = ctx.device()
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
                        .color_format(ctx.image_format())
                        .depth_format(ctx.depth_format())
                        .layout(*layout)
                        .shader(shaders.standard_vert(), hgn::shader_stage_flag_bits::vertex)
                        .shader(shaders.frag(), hgn::shader_stage_flag_bits::fragment)
                        .create();
        if (not pipe) return akr::throw_runtime("Failed to create pipeline.");

        return standard_renderer{std::move(*layout), std::move(*pipe)};
    }

    [[nodiscard]] auto layout() noexcept -> hgn::pipeline_layout& { return layout_; }

    void render(hgn::command_buffer& cmd, buffer_container& buffers) noexcept {
        cmd.bind_pipeline(pipe_);

        buffers.vertex().cpy(floor_.vertices.get());
        buffers.index().cpy(floor_.indices);
        cmd.push_constants(layout_, hgn::shader_stage_flag_bits::vertex, floor_.vertices.model());
        cmd.draw_indexed(static_cast<std::uint32_t>(floor_.indices.size()), 1, 0, 0, 0);
    }

  private:
    standard_renderer(hgn::pipeline_layout layout, hgn::graphics_pipeline pipe) noexcept
        : layout_{std::move(layout)}, pipe_{std::move(pipe)} {}

    hgn::pipeline_layout   layout_;
    hgn::graphics_pipeline pipe_;
    mesh                   floor_{create_floor()};
};
}  // namespace use