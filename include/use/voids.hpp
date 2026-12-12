#pragma once

#include <array>
#include <cstddef>
#include <expected>
#include <hgn/buffer.hpp>
#include <optional>
#include <span>
#include "akr/akr.hpp"
#include "hgn/allocator.hpp"
#include "hgn/compute.hpp"
#include "hgn/descriptor.hpp"
#include "hgn/enums.hpp"
#include "hgn/rendering.hpp"
#include "sui/context.hpp"
#include "use/structs.hpp"

namespace use {
class voids_system final {
    static constexpr auto fish_count = 1000;
    static constexpr auto size       = sizeof(fish) * fish_count;

  public:
    [[nodiscard]] static auto create(
        sui::rendering_system&      rs,
        hgn::shader_module&         compute,
        const std::span<const fish> fishes = {}
    ) noexcept -> std::expected<voids_system, akr::error> {
        auto storage1 = create_storage(rs.allocator());
        auto storage2 = create_storage(rs.allocator());
        if (not storage1 or not storage2)
            return akr::throw_runtime("Failed to create storage buffer.");

        auto staging = rs.allocator()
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

        auto& cmd = rs.command();
        if (not cmd.begin()) return akr::throw_runtime("Failed to begin command buffer.");

        staging->cpy(fishes);
        cmd.cpy_buffer(*staging, *storage1);

        if (not cmd.end()) return akr::throw_runtime("Failed to end command buffer.");

        if (not rs.graphics_compute_queue().get_submitter().command_buffer(cmd).submit())
            return akr::throw_runtime("Failed to submit.");

        if (not rs.graphics_compute_queue().wait_idle())
            return akr::throw_runtime("Failed to wait queue.");

        auto shader_layout = rs.device()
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

        auto set1 = rs.descriptor_pool().get_descriptor_set(*shader_layout);
        auto set2 = rs.descriptor_pool().get_descriptor_set(*shader_layout);
        if (not set1 or not set2) return akr::throw_runtime("Failed to get descriptor set.");

        set1->get_writer()
            .get_pusher()
            .binding(0)
            .buffer(*storage1)
            .type(hgn::descriptor_type::storage_buffer)
            .push()
            .get_pusher()
            .binding(1)
            .buffer(*storage2)
            .type(hgn::descriptor_type::storage_buffer)
            .push()
            .write();

        set2->get_writer()
            .get_pusher()
            .binding(0)
            .buffer(*storage2)
            .type(hgn::descriptor_type::storage_buffer)
            .push()
            .get_pusher()
            .binding(1)
            .buffer(*storage1)
            .type(hgn::descriptor_type::storage_buffer)
            .push()
            .write();

        auto layout = rs.device()
                          .get_pipeline_layout_creator()
                          .add_layout(*shader_layout)
                          .get_push_constant_adder()
                          .size(sizeof(push_constant_comp))
                          .stage_flags(hgn::shader_stage_flag_bits::compute)
                          .push()
                          .create();
        if (not layout) return akr::throw_runtime("Failed to create pipeline layout.");

        auto pipe = rs.device().create_compute_pipeline(*layout, compute);
        if (not pipe) return akr::throw_runtime("Failed to create pipeline.");

        return voids_system{
            {std::move(*storage1), std::move(*storage2)},
            std::move(*shader_layout),
            {*set1, *set2},
            std::move(*layout),
            std::move(*pipe)
        };
    }

  private:
    voids_system(
        std::array<hgn::buffer, 2>         buffers,
        hgn::descriptor_set_layout         shader_layout,
        std::array<hgn::descriptor_set, 2> sets,
        hgn::pipeline_layout               layout,
        hgn::compute_pipeline              pipe
    ) noexcept
        : buffers_{std::move(buffers)},
          shader_layout_{std::move(shader_layout)},
          sets_{sets},
          layout_{std::move(layout)},
          pipe_{std::move(pipe)} {}

    [[nodiscard]] static auto create_storage(hgn::allocator& allocator
    ) noexcept -> std::optional<hgn::buffer> {
        auto buffer = allocator.get_buffer_creator()
                          .size(size)
                          .usage(hgn::buffer_usage_flag_bits::storage_buffer)
                          .flags(hgn::allocation_create_flag_bits::none)
                          .memory_usage(hgn::memory_usage::auto_prefer_device)
                          .create();

        return buffer ? std::optional{std::move(*buffer)} : std::nullopt;
    }

    std::array<hgn::buffer, 2>         buffers_;
    hgn::descriptor_set_layout         shader_layout_;
    std::array<hgn::descriptor_set, 2> sets_;
    hgn::pipeline_layout               layout_;
    hgn::compute_pipeline              pipe_;
    [[maybe_unused]] std::size_t       ping_pong_{};
};
}  // namespace use