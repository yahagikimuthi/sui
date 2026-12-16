#pragma once

#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <expected>

#include <akr/akr.hpp>
#include <hgn/allocator.hpp>
#include <hgn/buffer.hpp>
#include <hgn/enums.hpp>

#include "use/shader/macro.h"
#include "use/structs.hpp"

namespace use {
[[nodiscard]] constexpr auto operator""_kb(unsigned long long n) noexcept -> std::uint64_t {
    return n * 1024;
}

[[nodiscard]] constexpr auto operator""_mb(unsigned long long n) noexcept -> std::uint64_t {
    return n * 1024 * 1024;
}

class buffer_container final {
  public:
    [[nodiscard]] static auto create(hgn::allocator& allocator
    ) noexcept -> std::expected<buffer_container, akr::error> {
        auto vert = allocator.get_buffer_creator()
                        .size(320_kb)
                        .usage(hgn::buffer_usage_flag_bits::vertex)
                        .flags(
                            hgn::allocation_create_flag_bits::host_access_sequential_write |
                            hgn::allocation_create_flag_bits::mapped
                        )
                        .memory_usage(hgn::memory_usage::none)
                        .create();
        if (not vert) return akr::throw_runtime("Failed to create vertex buffer.");

        auto index = allocator.get_buffer_creator()
                         .size(40_kb)
                         .usage(hgn::buffer_usage_flag_bits::index)
                         .flags(
                             hgn::allocation_create_flag_bits::host_access_sequential_write |
                             hgn::allocation_create_flag_bits::mapped
                         )
                         .memory_usage(hgn::memory_usage::none)
                         .create();
        if (not index) return akr::throw_runtime("Failed to create index buffer.");

        auto uniform = allocator.get_buffer_creator()
                           .size(sizeof(uniform_buffer_object))
                           .usage(hgn::buffer_usage_flag_bits::uniform)
                           .flags(
                               hgn::allocation_create_flag_bits::host_access_sequential_write |
                               hgn::allocation_create_flag_bits::mapped
                           )
                           .memory_usage(hgn::memory_usage::none)
                           .create();
        if (not uniform) return akr::throw_runtime("Failed to create uniform buffer.");

        auto storage1 = allocator.get_buffer_creator()
                            .size(sizeof(fish) * FISH_COUNT)
                            .usage(
                                hgn::buffer_usage_flag_bits::storage_buffer |
                                hgn::buffer_usage_flag_bits::transfer_dst
                            )
                            .flags(hgn::allocation_create_flag_bits::none)
                            .memory_usage(hgn::memory_usage::device)
                            .create();

        auto storage2 = allocator.get_buffer_creator()
                            .size(sizeof(fish) * FISH_COUNT)
                            .usage(hgn::buffer_usage_flag_bits::storage_buffer)
                            .flags(hgn::allocation_create_flag_bits::none)
                            .memory_usage(hgn::memory_usage::device)
                            .create();
        if (not storage1 or not storage2)
            return akr::throw_runtime("Failed to create storage buffer.");

        return buffer_container{
            std::move(*vert),
            std::move(*index),
            std::move(*uniform),
            {std::move(*storage1), std::move(*storage2)}
        };
    }

    [[nodiscard]] auto vertex() noexcept -> hgn::buffer& { return vertex_; }

    [[nodiscard]] auto index() noexcept -> hgn::buffer& { return index_; }

    [[nodiscard]] auto uniform() noexcept -> hgn::buffer& { return uniform_; }

    [[nodiscard]] auto storage(const std::size_t i) noexcept -> hgn::buffer& {
        return storages_[i];
    }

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