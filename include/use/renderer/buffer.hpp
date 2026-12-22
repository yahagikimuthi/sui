// This file is part of sui.

// Copyright © 2026 yahagikimuthi

// sui is free software: you can redistribute it and/or modify it under the terms of the GNU General
// Public License as published by the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.

// sui is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the
// implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General
// Public License for more details.

// You should have received a copy of the GNU General Public License along with sui. If not, see
// <https://www.gnu.org/licenses/>.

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
    explicit buffer_container(hgn::allocator& allocator) noexcept
        : buffer_container(create(allocator)) {}

    [[nodiscard]] auto vertex() noexcept -> hgn::buffer& { return vertex_; }

    [[nodiscard]] auto index() noexcept -> hgn::buffer& { return index_; }

    [[nodiscard]] auto uniform() noexcept -> hgn::buffer& { return uniform_; }

    [[nodiscard]] auto fish(const std::size_t i) noexcept -> hgn::buffer& { return fishes_[i]; }

    [[nodiscard]] auto cell_indices() noexcept -> hgn::buffer& { return cell_indices_; }

    void reset() noexcept {
        vertex_.reset();
        index_.reset();
        uniform_.reset();
    }

  private:
    [[nodiscard]] static auto create(hgn::allocator& allocator) noexcept -> buffer_container {
        auto vert = allocator.get_buffer_creator()
                        .size(320_kb)
                        .usage(hgn::buffer_usage_flag_bits::vertex)
                        .flags(
                            hgn::allocation_create_flag_bits::host_access_sequential_write |
                            hgn::allocation_create_flag_bits::mapped
                        )
                        .memory_usage(hgn::memory_usage::none)
                        .create();
        assert(vert and "Failed to create vertex buffer.");

        auto index = allocator.get_buffer_creator()
                         .size(40_kb)
                         .usage(hgn::buffer_usage_flag_bits::index)
                         .flags(
                             hgn::allocation_create_flag_bits::host_access_sequential_write |
                             hgn::allocation_create_flag_bits::mapped
                         )
                         .memory_usage(hgn::memory_usage::none)
                         .create();
        assert(index and "Failed to create index buffer.");

        auto uniform = allocator.get_buffer_creator()
                           .size(sizeof(uniform_buffer_object))
                           .usage(hgn::buffer_usage_flag_bits::uniform)
                           .flags(
                               hgn::allocation_create_flag_bits::host_access_sequential_write |
                               hgn::allocation_create_flag_bits::mapped
                           )
                           .memory_usage(hgn::memory_usage::none)
                           .create();
        assert(uniform and "Failed to create uniform buffer.");

        auto storage1 = allocator.get_buffer_creator()
                            .size(sizeof(struct fish) * FISH_COUNT)
                            .usage(
                                hgn::buffer_usage_flag_bits::storage_buffer |
                                hgn::buffer_usage_flag_bits::transfer_dst
                            )
                            .flags(
                                hgn::allocation_create_flag_bits::host_access_sequential_write |
                                hgn::allocation_create_flag_bits::mapped
                            )
                            .memory_usage(hgn::memory_usage::none)
                            .create();

        auto storage2 = allocator.get_buffer_creator()
                            .size(sizeof(struct fish) * FISH_COUNT)
                            .usage(hgn::buffer_usage_flag_bits::storage_buffer)
                            .flags(
                                hgn::allocation_create_flag_bits::host_access_sequential_write |
                                hgn::allocation_create_flag_bits::mapped
                            )
                            .memory_usage(hgn::memory_usage::none)
                            .create();
        assert(storage1 and storage2 and "Failed to create storage buffers.");

        auto hash = allocator.get_buffer_creator()
                        .size(sizeof(hash_params) * FISH_COUNT)
                        .usage(hgn::buffer_usage_flag_bits::storage_buffer)
                        .flags(
                            hgn::allocation_create_flag_bits::host_access_sequential_write |
                            hgn::allocation_create_flag_bits::mapped
                        )
                        .memory_usage(hgn::memory_usage::none)
                        .create();
        assert(hash);

        return buffer_container{
            std::move(*vert),
            std::move(*index),
            std::move(*uniform),
            {std::move(*storage1), std::move(*storage2)},
            std::move(*hash)
        };
    }

    buffer_container(
        hgn::buffer                vertex,
        hgn::buffer                index,
        hgn::buffer                uniform,
        std::array<hgn::buffer, 2> storages,
        hgn::buffer                hash
    ) noexcept
        : vertex_{std::move(vertex)},
          index_{std::move(index)},
          uniform_{std::move(uniform)},
          fishes_{std::move(storages)},
          cell_indices_{std::move(hash)} {}

    hgn::buffer                vertex_;
    hgn::buffer                index_;
    hgn::buffer                uniform_;
    std::array<hgn::buffer, 2> fishes_;
    hgn::buffer                cell_indices_;
};
}  // namespace use