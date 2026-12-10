#pragma once

#include <vulkan/vulkan_core.h>
#include <cassert>
#include <expected>

#include <akr/akr.hpp>
#include <hgn/allocator.hpp>
#include <hgn/device.hpp>
#include <hgn/enums.hpp>

#include "hgn/buffer.hpp"
#include "sui/context.hpp"
#include "sui/detail/others.hpp"

namespace use {
class buffers final {
  public:
    [[nodiscard]] static auto create(sui::rendering_system& rs
    ) noexcept -> std::expected<buffers, akr::error> {
        auto vertex = rs.hard()
                          .allocator()
                          .get_buffer_creator()
                          .size(10000)
                          .usage(hgn::buffer_usage_flag_bits::vertex)
                          .flags(
                              hgn::allocation_create_flag_bits::host_access_sequential_write_bit |
                              hgn::allocation_create_flag_bits::mapped_bit
                          )
                          .memory_usage(hgn::memory_usage::automatic)
                          .create();
        if (not vertex) return akr::throw_runtime("Failed to create vertex buffer.");

        auto index = rs.hard()
                         .allocator()
                         .get_buffer_creator()
                         .size(10000)
                         .usage(hgn::buffer_usage_flag_bits::index)
                         .flags(
                             hgn::allocation_create_flag_bits::host_access_sequential_write_bit |
                             hgn::allocation_create_flag_bits::mapped_bit
                         )
                         .memory_usage(hgn::memory_usage::automatic)
                         .create();
        if (not index) return akr::throw_runtime("Failed to create index buffer.");

        auto uniform = rs.hard()
                           .allocator()
                           .get_buffer_creator()
                           .size(sizeof(sui::uniform_buffer_object))
                           .usage(hgn::buffer_usage_flag_bits::uniform)
                           .flags(
                               hgn::allocation_create_flag_bits::host_access_sequential_write_bit |
                               hgn::allocation_create_flag_bits::mapped_bit
                           )
                           .memory_usage(hgn::memory_usage::automatic)
                           .create();
        if (not uniform) return akr::throw_runtime("Failed to create uniform buffer.");
        return buffers{std::move(*vertex), std::move(*index), std::move(*uniform)};
    }

    [[nodiscard]] auto vertex() noexcept -> hgn::buffer& { return vertex_; }

    [[nodiscard]] auto index() noexcept -> hgn::buffer& { return index_; }

    [[nodiscard]] auto uniform() noexcept -> hgn::buffer& { return uniform_; }

    void reset() noexcept {
        vertex_.reset();
        index_.reset();
        uniform_.reset();
    }

  private:
    buffers(hgn::buffer vertex, hgn::buffer index, hgn::buffer uniform) noexcept
        : vertex_{std::move(vertex)}, index_{std::move(index)}, uniform_{std::move(uniform)} {}

    hgn::buffer vertex_;
    hgn::buffer index_;
    hgn::buffer uniform_;
};
}  // namespace use