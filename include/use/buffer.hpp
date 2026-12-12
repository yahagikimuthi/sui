#pragma once

#include <vulkan/vulkan_core.h>
#include <array>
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
class buffer_container final {
  public:
    [[nodiscard]] static auto create(sui::rendering_system& rs
    ) noexcept -> std::expected<buffer_container, akr::error> {
        auto vertex = rs.allocator()
                          .get_buffer_creator()
                          .size(10000)
                          .usage(hgn::buffer_usage_flag_bits::vertex)
                          .flags(
                              hgn::allocation_create_flag_bits::host_access_sequential_write |
                              hgn::allocation_create_flag_bits::mapped
                          )
                          .memory_usage(hgn::memory_usage::automatic)
                          .create();
        if (not vertex) return akr::throw_runtime("Failed to create vertex buffer.");

        auto index = rs.allocator()
                         .get_buffer_creator()
                         .size(10000)
                         .usage(hgn::buffer_usage_flag_bits::index)
                         .flags(
                             hgn::allocation_create_flag_bits::host_access_sequential_write |
                             hgn::allocation_create_flag_bits::mapped
                         )
                         .memory_usage(hgn::memory_usage::automatic)
                         .create();
        if (not index) return akr::throw_runtime("Failed to create index buffer.");

        auto uniform = rs.allocator()
                           .get_buffer_creator()
                           .size(sizeof(sui::uniform_buffer_object))
                           .usage(hgn::buffer_usage_flag_bits::uniform)
                           .flags(
                               hgn::allocation_create_flag_bits::host_access_sequential_write |
                               hgn::allocation_create_flag_bits::mapped
                           )
                           .memory_usage(hgn::memory_usage::automatic)
                           .create();
        if (not uniform) return akr::throw_runtime("Failed to create uniform buffer.");

        auto storage1 = rs.allocator()
                            .get_buffer_creator()
                            .size(10000)
                            .usage(hgn::buffer_usage_flag_bits::storage_buffer)
                            .flags(hgn::allocation_create_flag_bits::none)
                            .memory_usage(hgn::memory_usage::auto_prefer_device)
                            .create();

        auto storage2 = rs.allocator()
                            .get_buffer_creator()
                            .size(10000)
                            .usage(hgn::buffer_usage_flag_bits::storage_buffer)
                            .flags(hgn::allocation_create_flag_bits::none)
                            .memory_usage(hgn::memory_usage::auto_prefer_device)
                            .create();
        if (not storage1 or not storage2)
            return akr::throw_runtime("Failed to create storage buffer.");

        return buffer_container{
            std::move(*vertex),
            std::move(*index),
            std::move(*uniform),
            {std::move(*storage1), std::move(*storage2)}
        };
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
    buffer_container(
        hgn::buffer                vertex,
        hgn::buffer                index,
        hgn::buffer                uniform,
        std::array<hgn::buffer, 2> storages
    ) noexcept
        : vertex_{std::move(vertex)},
          index_{std::move(index)},
          uniform_{std::move(uniform)},
          storages_{std::move(storages)} {}

    hgn::buffer                vertex_;
    hgn::buffer                index_;
    hgn::buffer                uniform_;
    std::array<hgn::buffer, 2> storages_;
};
}  // namespace use