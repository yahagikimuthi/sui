// This file is part of sui.

// Copyright © 2026 yahagikimuthi

// sui is free software: you can redistribute it and/or modify it under the terms of the GNU
// General Public License as published by the Free Software Foundation, either version 3 of the
// License, or (at your option) any later version.

// sui is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even
// the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General
// Public License for more details.

// You should have received a copy of the GNU General Public License along with sui; see the
// file COPYING. If not, see <https://www.gnu.org/licenses/>.

#pragma once

#include <expected>

#include "akr/akr.hpp"
#include "hgn/enums.hpp"
#include "hgn/image.hpp"
#include "sbwi/sbwi.hpp"
#include "use/mesh.hpp"
#include "use/obj.hpp"
#include "use/renderer/container.hpp"
#include "use/vk.hpp"

namespace use {
class mesh_container final {
  public:
    [[nodiscard]] static auto create(vk_context& vk
    ) noexcept -> std::expected<mesh_container, akr::error> {
        auto fish = load_ply("../assets/fish.ply");
        if (not fish) return fish.error().rethrow_runtime("Failed to load fish object from file.");

        auto fish_img = create_fish_image(vk);
        if (not fish_img) return fish_img.error().rethrow_runtime("Failed to create fish images.");

        auto white_img = create_white_image(vk);

        auto sampler = vk.device().create_sampler();
        assert(sampler);

        return mesh_container{
            std::move(*fish), std::move(*fish_img), std::move(white_img), std::move(*sampler)
        };
    }

    [[nodiscard]] auto floor() noexcept -> vertex_vector& { return floor_; }

    [[nodiscard]] auto fish() noexcept -> vertex_vector& { return fish_; }

    [[nodiscard]] auto fish_image() noexcept -> image<1>& { return fish_img_; }

    [[nodiscard]] auto sampler() noexcept -> hgn::sampler& { return sampler_; }

    [[nodiscard]] auto white_image() noexcept -> image<1>& { return white_; }

  private:
    explicit mesh_container(
        vertex_vector fish, image<1> fish_img, image<1> white_img, hgn::sampler sampler
    ) noexcept
        : fish_{std::move(fish)},
          fish_img_{std::move(fish_img)},
          white_{std::move(white_img)},
          sampler_{std::move(sampler)} {}

    [[nodiscard]] static auto create_fish_image(vk_context& vk
    ) noexcept -> std::expected<image<1>, akr::error> {
        auto pixel = sbwi::create_image("../assets/fish.png", sbwi::format::rgb_alpha);
        if (not pixel) return akr::throw_runtime("Failed to create fish pixel.");

        auto staging = vk.allocator()
                           .get_buffer_creator()
                           .size(20000000)
                           .flags(
                               hgn::allocation_create_flag_bits::host_access_sequential_write |
                               hgn::allocation_create_flag_bits::mapped
                           )
                           .usage(hgn::buffer_usage_flag_bits::transfer_src)
                           .memory_usage(hgn::memory_usage::none)
                           .create();
        assert(staging);

        staging->ranged_cpy(std::span<std::byte>{
            pixel->data(),
            static_cast<std::uint64_t>(pixel->width()) * pixel->height() * pixel->channels()
        });

        auto img =
            vk.allocator()
                .get_image_creator()
                .extent(pixel->width(), pixel->height())
                .format(hgn::format::b8g8r8a8_srgb)
                .usage(
                    hgn::image_usage_flag_bits::sampled | hgn::image_usage_flag_bits::transfer_dst
                )
                .create();
        assert(img);

        auto&                 cmd    = vk.command();
        [[maybe_unused]] auto result = cmd.begin();
        assert(result);

        cmd.get_image_barrier_executor()
            .image(*img)
            .layout(hgn::image_layout::undefined, hgn::image_layout::transfer_dst_optimal)
            .aspect_mask(hgn::image_aspect_flag_bits::color)
            .access_mask(hgn::access_flag_bits::none, hgn::access_flag_bits::transfer_write)
            .barrier(
                hgn::pipeline_stage_flag_bits::top_of_pipe, hgn::pipeline_stage_flag_bits::transfer
            );

        cmd.cpy_buffer_to_image(*staging, *img, pixel->width(), pixel->height());

        cmd.get_image_barrier_executor()
            .image(*img)
            .layout(
                hgn::image_layout::transfer_dst_optimal, hgn::image_layout::shader_read_only_optimal
            )
            .aspect_mask(hgn::image_aspect_flag_bits::color)
            .access_mask(hgn::access_flag_bits::transfer_write, hgn::access_flag_bits::shader_read)
            .barrier(
                hgn::pipeline_stage_flag_bits::transfer,
                hgn::pipeline_stage_flag_bits::fragment_shader
            );

        result = cmd.end();
        assert(result);

        result = vk.graphics_queue().get_submitter().command_buffer(cmd).submit();
        assert(result);

        result = vk.graphics_queue().wait_idle();
        assert(result);

        auto view = vk.device()
                        .get_image_view_creator()
                        .image(*img)
                        .aspect_mask(hgn::image_aspect_flag_bits::color)
                        .format(hgn::format::b8g8r8a8_srgb)
                        .create();
        assert(view);

        auto out = image<1>{std::move(*img)};
        out.push(std::move(*view));

        return out;
    }

    [[nodiscard]] static auto create_white_image(vk_context& vk) noexcept -> image<1> {
        constexpr auto white_pixel = 0xFFFFFFFFu;

        auto raw =
            vk.allocator()
                .get_image_creator()
                .extent(1, 1)
                .format(hgn::format::r8g8b8a8_unorm)
                .usage(
                    hgn::image_usage_flag_bits::sampled | hgn::image_usage_flag_bits::transfer_dst
                )
                .create();
        assert(raw);

        auto img = image<1>{std::move(*raw)};

        auto staging = vk.allocator()
                           .get_buffer_creator()
                           .size(sizeof(white_pixel))
                           .usage(hgn::buffer_usage_flag_bits::transfer_src)
                           .flags(
                               hgn::allocation_create_flag_bits::host_access_sequential_write |
                               hgn::allocation_create_flag_bits::mapped
                           )
                           .memory_usage(hgn::memory_usage::none)
                           .create();
        assert(staging);

        staging->cpy(white_pixel);

        auto& cmd = vk.command();

        [[maybe_unused]] auto result = cmd.begin();
        assert(result);

        cmd.get_image_barrier_executor()
            .image(img.img())
            .aspect_mask(hgn::image_aspect_flag_bits::color)
            .layout(hgn::image_layout::undefined, hgn::image_layout::transfer_dst_optimal)
            .access_mask(hgn::access_flag_bits::none, hgn::access_flag_bits::transfer_write)
            .barrier(
                hgn::pipeline_stage_flag_bits::top_of_pipe, hgn::pipeline_stage_flag_bits::transfer
            );

        cmd.cpy_buffer_to_image(*staging, img.img(), 1, 1);

        cmd.get_image_barrier_executor()
            .image(img.img())
            .aspect_mask(hgn::image_aspect_flag_bits::color)
            .layout(
                hgn::image_layout::transfer_dst_optimal, hgn::image_layout::shader_read_only_optimal
            )
            .access_mask(hgn::access_flag_bits::transfer_write, hgn::access_flag_bits::shader_read)
            .barrier(
                hgn::pipeline_stage_flag_bits::transfer,
                hgn::pipeline_stage_flag_bits::fragment_shader
            );

        result = cmd.end();
        assert(result);

        result = vk.graphics_queue().get_submitter().command_buffer(cmd).submit();
        assert(result);

        result = vk.graphics_queue().wait_idle();
        assert(result);

        auto view = vk.device()
                        .get_image_view_creator()
                        .image(img.img())
                        .aspect_mask(hgn::image_aspect_flag_bits::color)
                        .format(hgn::format::r8g8b8a8_unorm)
                        .create();
        assert(view);

        img.push(std::move(*view));

        return img;
    }

    vertex_vector floor_{create_floor()};
    vertex_vector fish_;
    image<1>      fish_img_;
    image<1>      white_;
    hgn::sampler  sampler_;
};
}  // namespace use