#pragma once

#include <cassert>
#include <expected>
#include <utility>

#include <akr/akr.hpp>
#include <hgn/buffer.hpp>
#include <hgn/compute.hpp>
#include <hgn/descriptor.hpp>
#include <hgn/descriptor_pool.hpp>
#include <hgn/enums.hpp>
#include <hgn/rendering.hpp>

#include "sui/context.hpp"
#include "sui/detail/others.hpp"

namespace use {
class compute_pipeline final {
  public:
    [[nodiscard]] static auto create(sui::rendering_system& rs
    ) noexcept -> std::expected<compute_pipeline, akr::error> {
        auto buffer = rs.hard()
                          .allocator()
                          .get_buffer_creator()
                          .size(10000)
                          .usage(
                              hgn::buffer_usage_flag_bits::storage_buffer |
                              hgn::buffer_usage_flag_bits::vertex
                          )
                          .create();
        if (not buffer) return akr::throw_runtime("Failed to create buffer.");

        const auto shader_code = sui::detail::read_file("../include/use/shader/comp.spv");
        if (not shader_code) return akr::throw_logic("Failed to read compute shader file.");
        auto shader = rs.hard().device().create_shader(*shader_code);
        if (not shader) return akr::throw_runtime("Failed to create compute shader.");

        auto shader_layout = rs.hard()
                                 .device()
                                 .get_descriptor_set_layout_creator()
                                 .get_binding_pusher()
                                 .binding(0)
                                 .shader_stage(hgn::shader_stage_flag_bits::compute)
                                 .type(hgn::descriptor_type::storage_buffer)
                                 .push()
                                 .create();
        if (not shader_layout) return akr::throw_runtime("Failed to create shader layout.");

        auto pool =
            rs.hard().device().create_descriptor_pool({hgn::descriptor_type::storage_buffer});
        if (not pool) return akr::throw_runtime("Failed to create descriptor pool.");

        auto set = pool->get_descriptor_set(*shader_layout);
        if (not set) return akr::throw_runtime("Failed to get descriptor set.");

        auto layout =
            rs.hard().device().get_pipeline_layout_creator().add_layout(*shader_layout).create();
        if (not layout) return akr::throw_runtime("Failed to create pipeline layout.");

        auto pipe = rs.hard().device().create_compute_pipeline(*layout, *shader);
        if (not pipe) return akr::throw_runtime("Failed to create compute pipeline.");

        return compute_pipeline{
            std::move(*buffer),
            std::move(*shader),
            std::move(*shader_layout),
            std::move(*pool),
            *set,
            std::move(*layout),
            std::move(*pipe)
        };
    }

  private:
    compute_pipeline(
        hgn::buffer                buffer,
        hgn::shader_module         shader,
        hgn::descriptor_set_layout shader_layout,
        hgn::descriptor_pool       pool,
        hgn::descriptor_set        set,
        hgn::pipeline_layout       layout,
        hgn::compute_pipeline      pipe
    ) noexcept
        : buffer_{std::move(buffer)},
          shader_{std::move(shader)},
          shader_layout_{std::move(shader_layout)},
          pool_{std::move(pool)},
          set_{set},
          layout_{std::move(layout)},
          pipe_{std::move(pipe)} {}

    hgn::buffer                buffer_;
    hgn::shader_module         shader_;
    hgn::descriptor_set_layout shader_layout_;
    hgn::descriptor_pool       pool_;
    hgn::descriptor_set        set_;
    hgn::pipeline_layout       layout_;
    hgn::compute_pipeline      pipe_;
};
}  // namespace use