#pragma once

#include <expected>

#include "akr/akr.hpp"
#include "hgn/enums.hpp"
#include "hgn/image.hpp"
#include "sbwi/sbwi.hpp"
#include "use/mesh.hpp"
#include "use/obj.hpp"
#include "use/vk.hpp"

namespace use {
class mesh_container final {
  public:
    [[nodiscard]] static auto create(vk_context& vk
    ) noexcept -> std::expected<mesh_container, akr::error> {
        auto fish = load_ply("../assets/fish.ply");
        if (not fish) return fish.error().rethrow_runtime("Failed to load fish object from file.");

        auto fish_pixel = sbwi::create_image("../assets/fish.png", sbwi::format::rgb_alpha);
        if (not fish_pixel) return akr::throw_runtime("Failed to create fish pixel.");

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
        if (not staging) return akr::throw_runtime("Failed to create staging buffer.");

        staging->cpy(std::span<std::byte>{
            fish_pixel->data(),
            static_cast<std::uint64_t>(fish_pixel->width()) * fish_pixel->height() *
                fish_pixel->channels()
        });

        auto fish_img =
            vk.allocator()
                .get_image_creator()
                .extent(fish_pixel->width(), fish_pixel->height())
                .format(hgn::format::b8g8r8a8_srgb)
                .usage(
                    hgn::image_usage_flag_bits::sampled | hgn::image_usage_flag_bits::transfer_dst
                )
                .create();
        if (not fish_img) return akr::throw_runtime("Failed to create fish image.");

        auto& cmd = vk.command();
        if (not cmd.begin()) return akr::throw_runtime("Failed to begin command buffer.");

        cmd.get_image_barrier_executor()
            .image(*fish_img)
            .layout(hgn::image_layout::undefined, hgn::image_layout::transfer_dst_optimal)
            .aspect_mask(hgn::image_aspect_flag_bits::color)
            .access_mask(hgn::access_flag_bits::none, hgn::access_flag_bits::transfer_write)
            .barrier(
                hgn::pipeline_stage_flag_bits::top_of_pipe, hgn::pipeline_stage_flag_bits::transfer
            );

        cmd.cpy_buffer_to_image(*staging, *fish_img, fish_pixel->width(), fish_pixel->height());

        cmd.get_image_barrier_executor()
            .image(*fish_img)
            .layout(
                hgn::image_layout::transfer_dst_optimal, hgn::image_layout::shader_read_only_optimal
            )
            .aspect_mask(hgn::image_aspect_flag_bits::color)
            .access_mask(hgn::access_flag_bits::transfer_write, hgn::access_flag_bits::shader_read)
            .barrier(
                hgn::pipeline_stage_flag_bits::transfer,
                hgn::pipeline_stage_flag_bits::fragment_shader
            );

        if (not cmd.end()) return akr::throw_runtime("Failed to end command buffer.");

        if (not vk.graphics_queue().get_submitter().command_buffer(cmd).submit())
            return akr::throw_runtime("Failed to submit.");

        if (not vk.graphics_queue().wait_idle()) return akr::throw_runtime("Failed to wait queue.");

        auto fish_view = vk.device()
                             .get_image_view_creator()
                             .image(*fish_img)
                             .aspect_mask(hgn::image_aspect_flag_bits::color)
                             .format(hgn::format::b8g8r8a8_srgb)
                             .create();
        if (not fish_view) return akr::throw_runtime("Failed to create image view.");

        auto sampler = vk.device().create_sampler();
        if (not sampler) return akr::throw_runtime("Failed to create sampler.");

        return mesh_container{
            std::move(*fish), std::move(*fish_img), std::move(*fish_view), std::move(*sampler)
        };
    }

    [[nodiscard]] auto floor() noexcept -> vertex_vector& { return floor_; }

    [[nodiscard]] auto fish() noexcept -> uv_vertex_vector& { return fish_; }

    [[nodiscard]] auto fish_image() noexcept -> hgn::image& { return fish_img_; }

    [[nodiscard]] auto fish_view() noexcept -> hgn::image_view& { return fish_view_; }

    [[nodiscard]] auto sampler() noexcept -> hgn::sampler& { return sampler_; }

  private:
    explicit mesh_container(
        uv_vertex_vector fish, hgn::image fish_img, hgn::image_view fish_view, hgn::sampler sampler
    ) noexcept
        : fish_{std::move(fish)},
          fish_img_{std::move(fish_img)},
          fish_view_{std::move(fish_view)},
          sampler_{std::move(sampler)} {}

    vertex_vector    floor_{create_floor()};
    uv_vertex_vector fish_;
    hgn::image       fish_img_;
    hgn::image_view  fish_view_;
    hgn::sampler     sampler_;
};
}  // namespace use