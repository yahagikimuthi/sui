#pragma once

#include "use/renderer/descriptor/descriptor.hpp"
#include "use/shader/shader.hpp"
#include "use/vk.hpp"

namespace use {
[[nodiscard]] inline auto create_standard_graphics_pipeline(
    vk_context& vk, descriptor_container& descs, shader_container& shaders
) noexcept -> graphics_pipeline<1> {
    auto layout =
        vk.device()
            .get_pipeline_layout_creator()
            .add_layout(descs.global().layout())
            .add_layout(descs.floor().layout())
            .push_constant_range(sizeof(push_graphics), hgn::shader_stage_flag_bits::vertex)
            .create();
    assert(layout);

    auto pipe = vk.device()
                    .get_graphics_pipeline_creator()
                    .size(sizeof(vertex))
                    .push_attribute(0)
                    .offset(offsetof(vertex, position))
                    .format(hgn::format::r32g32b32_sfloat)
                    .push()
                    .push_attribute(1)
                    .offset(offsetof(vertex, normal))
                    .format(hgn::format::r32g32b32_sfloat)
                    .push()
                    .push_attribute(2)
                    .offset(offsetof(vertex, uv))
                    .format(hgn::format::r32g32_sfloat)
                    .push()
                    .color_format(vk.image_format())
                    .depth_format(vk.depth_format())
                    .layout(*layout)
                    .shader(shaders.standard_vert(), hgn::shader_stage_flag_bits::vertex)
                    .shader(shaders.common_frag(), hgn::shader_stage_flag_bits::fragment)
                    .create();
    assert(pipe);

    auto out = graphics_pipeline<1>{std::move(*layout)};
    out.push(std::move(*pipe));
    return out;
}
}  // namespace use