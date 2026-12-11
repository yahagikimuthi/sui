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

#include "hgn/command.hpp"
#include "hgn/queue.hpp"
#include "hgn/sync.hpp"
#include "sui/context.hpp"
#include "sui/detail/others.hpp"
#include "use/structs.hpp"

namespace use {
class compute final {
    static constexpr auto fish_count  = 1000;
    static constexpr auto buffer_size = sizeof(fish) * fish_count;

  public:
    [[nodiscard]] static auto create(
        sui::rendering_system& rs, const std::span<const fish> fishes = {}
    ) noexcept -> std::expected<compute, akr::error> {
        auto first_storage = rs.hard()
                                 .allocator()
                                 .get_buffer_creator()
                                 .size(buffer_size)
                                 .usage(
                                     hgn::buffer_usage_flag_bits::storage_buffer |
                                     hgn::buffer_usage_flag_bits::vertex
                                 )
                                 .flags(hgn::allocation_create_flag_bits::none)
                                 .memory_usage(hgn::memory_usage::auto_prefer_device)
                                 .create();
        if (not first_storage) return akr::throw_runtime("Failed to create storage buffer.");

        auto second_storage = rs.hard()
                                  .allocator()
                                  .get_buffer_creator()
                                  .size(buffer_size)
                                  .usage(
                                      hgn::buffer_usage_flag_bits::storage_buffer |
                                      hgn::buffer_usage_flag_bits::vertex
                                  )
                                  .flags(hgn::allocation_create_flag_bits::none)
                                  .memory_usage(hgn::memory_usage::auto_prefer_device)
                                  .create();
        if (not second_storage) return akr::throw_runtime("Failed to create storage buffer.");

        auto staging = rs.hard()
                           .allocator()
                           .get_buffer_creator()
                           .size(buffer_size)
                           .usage(hgn::buffer_usage_flag_bits::transfer_src)
                           .flags(
                               hgn::allocation_create_flag_bits::host_access_sequential_write |
                               hgn::allocation_create_flag_bits::mapped
                           )
                           .memory_usage(hgn::memory_usage::automatic)
                           .create();
        if (not staging) return akr::throw_runtime("Failed to create staging buffer.");
        staging->cpy(fishes);

        auto& cmd = rs.command().buffer();
        if (not cmd.begin()) return akr::throw_runtime("Failed to begin command buffer.");

        cmd.cpy_buffer(*staging, *first_storage);

        if (not cmd.end()) return akr::throw_runtime("Failed to end command buffer.");
        if (not rs.frame()
                    .graphics_compute_queue()
                    .queue()
                    .get_submitter()
                    .command_buffer(cmd)
                    .submit())
            return akr::throw_runtime("Failed to submit.");

        if (not rs.hard().device().wait_idle()) return akr::throw_runtime("Failed to wait device.");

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

        auto first_set = pool->get_descriptor_set(*shader_layout);
        if (not first_set) return akr::throw_runtime("Failed to get descriptor set.");
        first_set->get_writer()
            .get_pusher()
            .binding(0)
            .buffer(*first_storage)
            .type(hgn::descriptor_type::storage_buffer)
            .push()
            .get_pusher()
            .binding(1)
            .buffer(*second_storage)
            .type(hgn::descriptor_type::storage_buffer)
            .push()
            .write();

        auto second_set = pool->get_descriptor_set(*shader_layout);
        if (not second_set) return akr::throw_runtime("Failed to get descriptor set.");
        second_set->get_writer()
            .get_pusher()
            .binding(0)
            .buffer(*second_storage)
            .type(hgn::descriptor_type::storage_buffer)
            .push()
            .get_pusher()
            .binding(1)
            .buffer(*first_storage)
            .type(hgn::descriptor_type::storage_buffer)
            .push()
            .write();

        auto layout = rs.hard()
                          .device()
                          .get_pipeline_layout_creator()
                          .add_layout(*shader_layout)
                          .get_push_constant_adder()
                          .size(sizeof(push_constant_comp))
                          .stage_flags(hgn::shader_stage_flag_bits::compute)
                          .push()
                          .create();
        if (not layout) return akr::throw_runtime("Failed to create pipeline layout.");

        auto pipe = rs.hard().device().create_compute_pipeline(*layout, *shader);
        if (not pipe) return akr::throw_runtime("Failed to create compute pipeline.");

        return compute{
            std::move(*first_storage),
            std::move(*second_storage),
            std::move(*shader),
            std::move(*shader_layout),
            std::move(*pool),
            *first_set,
            *second_set,
            std::move(*layout),
            std::move(*pipe)
        };
    }

    void execute(hgn::command_buffer& cmd, const float delta) noexcept {
        if (use_first_as_in_)
            cmd.bind_descriptor_set(layout_, first_set_, hgn::pipeline_bind_point::compute);
        else
            cmd.bind_descriptor_set(layout_, second_set_, hgn::pipeline_bind_point::compute);

        cmd.bind_pipeline(pipe_);

        cmd.push_constants(
            layout_,
            hgn::shader_stage_flag_bits::compute,
            push_constant_comp{.size = fish_count, .delta_time = delta}
        );
        cmd.dispatch((fish_count + 64 - 1) / 64, 1, 1);

        if (use_first_as_in_) {
            cmd.barrier_buffer(
                second_storage_,
                hgn::pipeline_stage_flag_bits::compute_shader,
                hgn::pipeline_stage_flag_bits::vertex_input
            );
        } else {
            cmd.barrier_buffer(
                first_storage_,
                hgn::pipeline_stage_flag_bits::compute_shader,
                hgn::pipeline_stage_flag_bits::vertex_input
            );
        }

        use_first_as_in_ = not use_first_as_in_;
    }

    [[nodiscard]] auto first_storage() noexcept -> hgn::buffer& { return first_storage_; }

    [[nodiscard]] auto second_storage() noexcept -> hgn::buffer& { return second_storage_; }

  private:
    compute(
        hgn::buffer                first_storage,
        hgn::buffer                second_storage,
        hgn::shader_module         shader,
        hgn::descriptor_set_layout shader_layout,
        hgn::descriptor_pool       pool,
        hgn::descriptor_set        first_set,
        hgn::descriptor_set        second_set,
        hgn::pipeline_layout       layout,
        hgn::compute_pipeline      pipe
    ) noexcept
        : first_storage_{std::move(first_storage)},
          second_storage_{std::move(second_storage)},
          shader_{std::move(shader)},
          shader_layout_{std::move(shader_layout)},
          pool_{std::move(pool)},
          first_set_{first_set},
          second_set_{second_set},
          layout_{std::move(layout)},
          pipe_{std::move(pipe)} {}

    hgn::buffer                first_storage_;
    hgn::buffer                second_storage_;
    hgn::shader_module         shader_;
    hgn::descriptor_set_layout shader_layout_;
    hgn::descriptor_pool       pool_;
    hgn::descriptor_set        first_set_;
    hgn::descriptor_set        second_set_;
    hgn::pipeline_layout       layout_;
    hgn::compute_pipeline      pipe_;
    bool                       use_first_as_in_{true};
};
}  // namespace use