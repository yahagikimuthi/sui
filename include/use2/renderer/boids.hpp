#pragma once

#include <array>
#include <cstddef>
#include <expected>
#include <hgn/buffer.hpp>
#include <span>

#include "akr/akr.hpp"
#include "hgn/allocator.hpp"
#include "hgn/compute.hpp"
#include "hgn/descriptor.hpp"
#include "hgn/enums.hpp"
#include "hgn/rendering.hpp"
#include "use2/renderer/buffer.hpp"
#include "use2/structs.hpp"
#include "use2/vk.hpp"

namespace use {
class boids_system final {
    static constexpr auto fish_count = 1000;
    static constexpr auto size       = sizeof(fish) * fish_count;

  public:
    [[nodiscard]] static auto create(
        vk_context&                 ctx,
        hgn::shader_module&         compute,
        buffer_container&           buffers,
        const std::span<const fish> fishes = {}
    ) noexcept -> std::expected<boids_system, akr::error> {
        auto staging = ctx.allocator()
                           .get_buffer_creator()
                           .size(size)
                           .usage(hgn::buffer_usage_flag_bits::transfer_src)
                           .flags(
                               hgn::allocation_create_flag_bits::host_access_sequential_write |
                               hgn::allocation_create_flag_bits::mapped
                           )
                           .memory_usage(hgn::memory_usage::automatic)
                           .create();
        if (not staging) return akr::throw_runtime("Failed to create staging buffer.");

        auto& cmd = ctx.command();
        if (not cmd.begin()) return akr::throw_runtime("Failed to begin command buffer.");

        staging->cpy(fishes);
        cmd.cpy_buffer(*staging, buffers.storage1());

        if (not cmd.end()) return akr::throw_runtime("Failed to end command buffer.");

        if (not ctx.compute_queue().get_submitter().command_buffer(cmd).submit())
            return akr::throw_runtime("Failed to submit.");

        if (not ctx.compute_queue().wait_idle()) return akr::throw_runtime("Failed to wait queue.");

        auto shader_layout = ctx.device()
                                 .get_descriptor_set_layout_creator()
                                 .get_binding_pusher()
                                 .binding(0)
                                 .shader_stage(hgn::shader_stage_flag_bits::compute)
                                 .type(hgn::descriptor_type::storage_buffer)
                                 .push()
                                 .get_binding_pusher()
                                 .binding(1)
                                 .shader_stage(hgn::shader_stage_flag_bits::compute)
                                 .type(hgn::descriptor_type::storage_buffer)
                                 .push()
                                 .create();
        if (not shader_layout) return akr::throw_runtime("Failed to create descriptor set layout.");

        auto set1 = ctx.descriptor_pool().get_descriptor_set(*shader_layout);
        auto set2 = ctx.descriptor_pool().get_descriptor_set(*shader_layout);
        if (not set1 or not set2) return akr::throw_runtime("Failed to get descriptor set.");

        set1->get_writer()
            .get_pusher()
            .binding(0)
            .buffer(buffers.storage1())
            .type(hgn::descriptor_type::storage_buffer)
            .push()
            .get_pusher()
            .binding(1)
            .buffer(buffers.storage2())
            .type(hgn::descriptor_type::storage_buffer)
            .push()
            .write();

        set2->get_writer()
            .get_pusher()
            .binding(0)
            .buffer(buffers.storage1())
            .type(hgn::descriptor_type::storage_buffer)
            .push()
            .get_pusher()
            .binding(1)
            .buffer(buffers.storage2())
            .type(hgn::descriptor_type::storage_buffer)
            .push()
            .write();

        auto layout = ctx.device()
                          .get_pipeline_layout_creator()
                          .add_layout(*shader_layout)
                          .get_push_constant_adder()
                          .size(sizeof(push_constant_comp))
                          .stage_flags(hgn::shader_stage_flag_bits::compute)
                          .push()
                          .create();
        if (not layout) return akr::throw_runtime("Failed to create pipeline layout.");

        auto pipe = ctx.device().create_compute_pipeline(*layout, compute);
        if (not pipe) return akr::throw_runtime("Failed to create pipeline.");

        return boids_system{
            std::move(*shader_layout), {*set1, *set2}, std::move(*layout), std::move(*pipe)
        };
    }

  private:
    boids_system(
        hgn::descriptor_set_layout         shader_layout,
        std::array<hgn::descriptor_set, 2> sets,
        hgn::pipeline_layout               layout,
        hgn::compute_pipeline              pipe
    ) noexcept
        : shader_layout_{std::move(shader_layout)},
          sets_{sets},
          layout_{std::move(layout)},
          pipe_{std::move(pipe)} {}

    hgn::descriptor_set_layout         shader_layout_;
    std::array<hgn::descriptor_set, 2> sets_;
    hgn::pipeline_layout               layout_;
    hgn::compute_pipeline              pipe_;
    [[maybe_unused]] std::size_t       ping_pong_{};
};
}  // namespace use