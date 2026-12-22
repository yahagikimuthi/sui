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

#include <cassert>
#include <expected>
#include <ranges>
#include <vector>

#include <hgn/instance.hpp>
#include "akr/akr.hpp"
#include "hgn/allocator.hpp"
#include "hgn/command.hpp"
#include "hgn/descriptor.hpp"
#include "hgn/descriptor_pool.hpp"
#include "hgn/device.hpp"
#include "hgn/enums.hpp"
#include "hgn/hgn.hpp"
#include "hgn/image.hpp"
#include "hgn/physical.hpp"
#include "hgn/queue.hpp"
#include "hgn/surface.hpp"
#include "hgn/swapchain.hpp"
#include "hgn/sync.hpp"
#include "kgm/kgm.hpp"
#include "kgm/window.hpp"
#include "use/shader/macro.h"

namespace use {
class vk_context final {
    struct queue_families final {
        hgn::queue_family graphics_compute;
        hgn::queue_family present;
    };

  public:
    explicit vk_context(kgm::window& win) noexcept : vk_context(create(win)) {}

    [[nodiscard]] auto device() noexcept -> hgn::device& { return dev_; }

    [[nodiscard]] auto allocator() noexcept -> hgn::allocator& { return allocator_; }

    [[nodiscard]] auto compute_queue() noexcept -> hgn::queue& { return graphics_compute_; }

    [[nodiscard]] auto graphics_queue() noexcept -> hgn::queue& { return graphics_compute_; }

    [[nodiscard]] auto command() noexcept -> hgn::command_buffer& { return cmd_; }

    [[nodiscard]] auto descriptor_pool() noexcept -> hgn::descriptor_pool& { return desc_pool_; }

    [[nodiscard]] auto empty_descriptor_set_layout() noexcept -> hgn::descriptor_set_layout& {
        return empty_layout_;
    }

    [[nodiscard]] auto image_format() const noexcept -> hgn::format {
        return swapchain_.image_format();
    }

    [[nodiscard]] auto depth_format() const noexcept -> hgn::format { return depth_view_.format(); }

    void begin(const std::uint32_t width, const std::uint32_t height) noexcept {
        if (not in_flight_.wait()) akr::terminate("Failed to wait fence.");
        if (resize_) {
            if (not dev_.wait_idle()) akr::terminate("Failed to wait device.");

            auto swapchain =
                dev_.get_swapchain_creator(surface_)
                    .extent(width, height)
                    .surface_format(
                        hgn::format::b8g8r8a8_srgb, hgn::color_space_khr::srgb_nonlinear
                    )
                    .present_mode(hgn::present_mode_khr::mailbox)
                    .queue_families(graphics_compute_family_, present_family_)
                    .old_swapchain(swapchain_)
                    .create();
            if (not swapchain) akr::terminate("Failed to create swapchain.");

            swapchain_ = std::move(*swapchain);

            auto images = swapchain_.get_images();
            if (not images) akr::terminate("Failed to get images from swapchain.");

            auto views = std::vector<hgn::image_view>{};
            views.reserve(images->size());
            for (auto& image : *images) {
                auto view = dev_.get_image_view_creator()
                                .image(image)
                                .aspect_mask(hgn::image_aspect_flag_bits::color)
                                .format(swapchain_.image_format())
                                .create();
                if (not view) akr::terminate("Failed to create color image view.");
                views.emplace_back(std::move(*view));
            }
            images_ = std::move(*images);
            views_  = std::move(views);

            auto depth_img = allocator_.get_image_creator()
                                 .extent(swapchain_.extent())
                                 .format(depth_img_.format())
                                 .usage(depth_img_.usage())
                                 .create();
            if (not depth_img) akr::terminate("Failed to create depth image.");
            depth_img_ = std::move(*depth_img);

            auto depth_view = dev_.get_image_view_creator()
                                  .image(depth_img_)
                                  .aspect_mask(depth_view_.aspect_mask())
                                  .format(depth_view_.format())
                                  .create();
            if (not depth_view) akr::terminate("Failed to create depth view.");
            depth_view_ = std::move(*depth_view);

            auto sem1 = dev_.create_semaphore();
            auto sem2 = dev_.create_semaphore();
            if (not sem1 or not sem2) akr::terminate("Failed to create semaphore.");
            image_available_ = std::move(*sem1);
            render_finished_ = std::move(*sem2);

            auto fen = dev_.create_fence();
            if (not fen) akr::terminate("Failed to create fence.");
            in_flight_ = std::move(*fen);

            resize_ = false;
        }

        const auto image_idx = swapchain_.acquire_next_image(image_available_);
        if (not image_idx) {
            if (window_resize(image_idx.error())) {
                resize_ = true;
                begin(width, height);
                return;
            }
            akr::terminate("Failed to acquire next image.");
        }
        image_idx_ = *image_idx;

        if (not cmd_.begin()) akr::terminate("Failed to begin command buffer.");

        cmd_.get_image_barrier_executor()
            .image(images_[image_idx_])
            .aspect_mask(hgn::image_aspect_flag_bits::color)
            .layout(hgn::image_layout::undefined, hgn::image_layout::color_attachment_optimal)
            .access_mask(hgn::access_flag_bits::none, hgn::access_flag_bits::color_attachment_write)
            .barrier(
                hgn::pipeline_stage_flag_bits::top_of_pipe,
                hgn::pipeline_stage_flag_bits::color_attachment_output
            );

        cmd_.get_image_barrier_executor()
            .image(depth_img_)
            .aspect_mask(hgn::image_aspect_flag_bits::depth)
            .layout(hgn::image_layout::undefined, hgn::image_layout::depth_attachment_optimal)
            .access_mask(
                hgn::access_flag_bits::none, hgn::access_flag_bits::depth_stencil_attachment_write
            )
            .barrier(
                hgn::pipeline_stage_flag_bits::top_of_pipe,
                hgn::pipeline_stage_flag_bits::early_fragment_tests
            );

        cmd_.set_extent(swapchain_.extent());
    }

    void begin_render() noexcept {
        cmd_.get_begin_renderer()
            .extent(swapchain_.extent())
            .color_image_view(views_[image_idx_])
            .clear_color(CLEAR_COLOR_R, CLEAR_COLOR_G, CLEAR_COLOR_B, 1.f)
            .depth_image_view(depth_view_)
            .begin();
    }

    void end() noexcept {
        cmd_.end_rendering();

        cmd_.get_image_barrier_executor()
            .image(images_[image_idx_])
            .aspect_mask(hgn::image_aspect_flag_bits::color)
            .layout(hgn::image_layout::color_attachment_optimal, hgn::image_layout::present_src_khr)
            .access_mask(hgn::access_flag_bits::color_attachment_write, hgn::access_flag_bits::none)
            .barrier(
                hgn::pipeline_stage_flag_bits::color_attachment_output,
                hgn::pipeline_stage_flag_bits::bottom_of_pipe
            );

        if (not cmd_.end()) akr::terminate("Failed to end command buffer.");

        if (not in_flight_.reset()) akr::terminate("Failed to reset fence.");
        if (not present_.get_submitter()
                    .command_buffer(cmd_)
                    .wait_semaphore(image_available_)
                    .signal_semaphore(render_finished_)
                    .wait_stage(hgn::pipeline_stage_flag_bits::color_attachment_output)
                    .submit(in_flight_))
            akr::terminate("Failed to submit.");

        const auto result = present_.get_present_executor()
                                .image_index(image_idx_)
                                .wait_semaphore(render_finished_)
                                .swapchain(swapchain_)
                                .present();

        if (result) {
            // Nothing
        } else if (window_resize(result.error())) {
            resize_ = true;
        } else {
            akr::terminate("Failed to present.");
        }
    }

  private:
    vk_context(
        hgn::instance                    instance,
        hgn::surface_khr                 surface,
        hgn::device                      dev,
        hgn::allocator                   allocator,
        hgn::queue_family                graphics_compute_family,
        hgn::queue                       graphics_compute,
        hgn::queue_family                present_family,
        hgn::queue                       present,
        hgn::swapchain_khr               swapchain,
        std::vector<hgn::borrowed_image> images,
        std::vector<hgn::image_view>     views,
        hgn::image                       depth_img,
        hgn::image_view                  depth_view,
        hgn::command_pool                cmd_pool,
        hgn::command_buffer              cmd,
        hgn::semaphore                   image_available,
        hgn::semaphore                   render_finished,
        hgn::fence                       in_flight,
        hgn::descriptor_pool             desc_pool,
        hgn::descriptor_set_layout       empty_layout
    ) noexcept
        : instance_{std::move(instance)},
          surface_{std::move(surface)},
          dev_{std::move(dev)},
          allocator_{std::move(allocator)},
          graphics_compute_family_{graphics_compute_family},
          graphics_compute_{graphics_compute},
          present_family_{present_family},
          present_{present},
          swapchain_{std::move(swapchain)},
          images_{std::move(images)},
          views_{std::move(views)},
          depth_img_{std::move(depth_img)},
          depth_view_{std::move(depth_view)},
          cmd_pool_{std::move(cmd_pool)},
          cmd_{cmd},
          image_available_{std::move(image_available)},
          render_finished_{std::move(render_finished)},
          in_flight_{std::move(in_flight)},
          desc_pool_{std::move(desc_pool)},
          empty_layout_{std::move(empty_layout)} {}

    [[nodiscard]] static auto create(kgm::window& win) noexcept -> vk_context {
        auto instance = hgn::instance_creator{}
                            .app_name("use")
                            .app_version(1, 0, 0)
                            .engine_name("No Engine")
                            .engine_version(1, 0, 0)
#ifndef NDEBUG
                            .debug(true)
#endif
                            .extensions(kgm::get_required_instance_extensions())
                            .create();
        assert(instance and "Failed to create instance.");

        auto surface = win.create_surface(*instance);
        assert(surface and "Failed to create surface.");

        auto physicals = instance->get_physicals();
        assert(physicals and "Failed to get physical devices.");

        auto suitable_physicals =
            *physicals | std::views::filter([&](hgn::physical_device& physical) noexcept -> bool {
                return find_queue_families(physical, *surface).has_value();
            });
        assert(not suitable_physicals.empty() and "Failed to find suitable queue families.");

        auto& physical = suitable_physicals.front();
        auto  families = *find_queue_families(physical, *surface);

        auto dev = physical.create_device(families.graphics_compute, true);
        assert(dev and "Failed to create device.");

        auto allocator = hgn::allocator_creator{}.instance(*instance).device(*dev).create();
        assert(allocator and "Failed to create allocator");

        auto graphics_compute = dev->get_queue(families.graphics_compute);
        auto present          = dev->get_queue(families.present);

        auto swapchain =
            dev->get_swapchain_creator(*surface)
                .extent(800, 600)
                .surface_format(hgn::format::b8g8r8a8_srgb, hgn::color_space_khr::srgb_nonlinear)
                .present_mode(hgn::present_mode_khr::mailbox)
                .queue_families(families.graphics_compute, families.present)
                .create();
        assert(swapchain and "Failed to create swapchain.");

        auto images = swapchain->get_images();
        assert(images and "Failed to get images from swapchain.");

        auto views = std::vector<hgn::image_view>{};
        views.reserve(images->size());
        for (auto& image : *images) {
            auto view = dev->get_image_view_creator()
                            .image(image)
                            .aspect_mask(hgn::image_aspect_flag_bits::color)
                            .format(swapchain->image_format())
                            .create();
            assert(view and "Failed to create image view.");
            views.emplace_back(std::move(*view));
        }

        auto aligned_formats =
            std::array{
                hgn::format::d32_sfloat,
                hgn::format::d24_unorm_s8_uint,
                hgn::format::d32_sfloat_s8_uint
            } |
            std::views::filter([&](hgn::format fmt) noexcept -> bool {
                return physical.is_supporting_depth_format(fmt);
            });

        assert(not aligned_formats.empty() and "Failed to find aligned depth format.");
        const auto depth_fmt = aligned_formats.front();
        auto       depth_img = allocator->get_image_creator()
                             .format(depth_fmt)
                             .extent(swapchain->extent())
                             .format(depth_fmt)
                             .usage(hgn::image_usage_flag_bits::depth_stencil_attachment)
                             .create();
        assert(depth_img and "Failed to create depth image.");

        auto depth_view = dev->get_image_view_creator()
                              .image(*depth_img)
                              .aspect_mask(hgn::image_aspect_flag_bits::depth)
                              .format(depth_fmt)
                              .create();
        assert(depth_view and "Failed to create depth view.");

        auto cmd_pool = dev->create_command_pool(families.graphics_compute);
        assert(cmd_pool and "Failed to create command pool.");

        auto cmd = cmd_pool->get_buffer();
        assert(cmd and "Failed to get command buffer.");

        auto image_available = dev->create_semaphore();
        auto render_finished = dev->create_semaphore();
        assert(image_available and render_finished and "Failed to create semaphores.");

        auto fence = dev->create_fence();
        assert(fence and "Failed to create fence.");

        auto desc_pool = dev->get_descriptor_pool_creator()
                             .push_type(hgn::descriptor_type::uniform_buffer, 1)
                             .push_type(hgn::descriptor_type::storage_buffer, 6)
                             .push_type(hgn::descriptor_type::sampled_image, 3)
                             .push_type(hgn::descriptor_type::sampler, 1)
                             .max_sets(6)
                             .create();
        assert(desc_pool and "Failed to create descriptor pool.");

        auto empty_layout = dev->get_descriptor_set_layout_creator().create();
        assert(empty_layout and "Failed to create empty descriptor set layout.");

        return vk_context{
            std::move(*instance),
            std::move(*surface),
            std::move(*dev),
            std::move(*allocator),
            families.graphics_compute,
            graphics_compute,
            families.present,
            present,
            std::move(*swapchain),
            std::move(*images),
            std::move(views),
            std::move(*depth_img),
            std::move(*depth_view),
            std::move(*cmd_pool),
            *cmd,
            std::move(*image_available),
            std::move(*render_finished),
            std::move(*fence),
            std::move(*desc_pool),
            std::move(*empty_layout)
        };
    }

    [[nodiscard]] static auto find_queue_families(
        hgn::physical_device& physical, hgn::surface_khr& surface
    ) noexcept -> std::optional<queue_families> {
        auto graphics_compute = std::optional<hgn::queue_family>{};
        auto present          = std::optional<hgn::queue_family>{};

        for (auto& family : physical.get_queue_families()) {
            if ((family.flags() & (hgn::queue_flag_bits::graphics | hgn::queue_flag_bits::compute)
                ) != hgn::queue_flag_bits::none)
                graphics_compute = family;

            const auto supporting = family.is_supporting_surface(surface);
            if (supporting and *supporting) present = family;
        }

        if (graphics_compute and present)
            return queue_families{.graphics_compute = *graphics_compute, .present = *present};
        return std::nullopt;
    }

    [[nodiscard]] static auto window_resize(const hgn::result result) noexcept -> bool {
        return result == hgn::result::error_out_of_date_khr or
               result == hgn::result::suboptimal_khr;
    }

    hgn::instance                    instance_;
    hgn::surface_khr                 surface_;
    hgn::device                      dev_;
    hgn::allocator                   allocator_;
    hgn::queue_family                graphics_compute_family_;
    hgn::queue                       graphics_compute_;
    hgn::queue_family                present_family_;
    hgn::queue                       present_;
    hgn::swapchain_khr               swapchain_;
    std::uint32_t                    image_idx_{};
    std::vector<hgn::borrowed_image> images_;
    std::vector<hgn::image_view>     views_;
    hgn::image                       depth_img_;
    hgn::image_view                  depth_view_;
    hgn::command_pool                cmd_pool_;
    hgn::command_buffer              cmd_;
    hgn::semaphore                   image_available_;
    hgn::semaphore                   render_finished_;
    hgn::fence                       in_flight_;
    hgn::descriptor_pool             desc_pool_;
    hgn::descriptor_set_layout       empty_layout_;
    bool                             resize_{false};
};
}  // namespace use