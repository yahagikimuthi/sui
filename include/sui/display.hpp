#pragma once

#include <expected>
#include <utility>
#include <vector>

#include <akr/akr.hpp>
#include <hgn/command.hpp>
#include <hgn/device.hpp>
#include <hgn/enums.hpp>
#include <hgn/image.hpp>
#include <hgn/surface.hpp>
#include <hgn/swapchain.hpp>
#include <hgn/sync.hpp>

#include "sui/frame.hpp"
#include "sui/hardware.hpp"

namespace sui {
class display final {
  public:
    [[nodiscard]] static auto create(hardware& hard, frame& frame) noexcept
        -> std::expected<display, akr::error> {
        auto& dev     = hard.device();
        auto& surface = hard.surface();

        auto swapchain =
            dev.get_swapchain_creator(surface)
                .extent(800, 600)
                .present_mode(hgn::present_mode_khr::mailbox)
                .surface_format(hgn::format::b8g8r8a8_srgb, hgn::color_space_khr::srgb_nonlinear)
                .queue_families(frame.graphics_queue().family(), frame.present_queue().family())
                .create();
        if (not swapchain) return akr::throw_runtime("Failed to create swapchain.");

        auto images = swapchain->get_images();
        if (not images) return akr::throw_runtime("Failed to get images from swapchain.");

        auto views = std::vector<hgn::image_view>{};
        for (auto& image : *images) {
            auto view = dev.get_image_view_creator()
                            .aspect_mask(hgn::image_aspect_flag_bits::color)
                            .image(image)
                            .format(swapchain->image_format())
                            .create();
            if (not view) return akr::throw_runtime("Failed to create image view.");

            views.emplace_back(std::move(*view));
        }

        return display{std::move(*swapchain), *images, std::move(views)};
    }

    [[nodiscard]] auto recreate(
        hardware& hard, frame& frame, const std::uint32_t width, const std::uint32_t height
    ) noexcept -> bool {
        auto swapchain =
            hard.device()
                .get_swapchain_creator(hard.surface())
                .extent(width, height)
                .present_mode(hgn::present_mode_khr::mailbox)
                .surface_format(hgn::format::b8g8r8a8_srgb, hgn::color_space_khr::srgb_nonlinear)
                .queue_families(frame.graphics_queue().family(), frame.present_queue().family())
                .old_swapchain(swapchain_)
                .create();
        if (not swapchain) return akr::fail("Failed to recreate swapchain.");

        auto images = swapchain->get_images();
        if (not images) return akr::fail("Failed to get images from swapchain.");

        auto views = std::vector<hgn::image_view>{};
        views.reserve(images->size());
        for (auto& image : *images) {
            auto view = hard.device()
                            .get_image_view_creator()
                            .image(image)
                            .aspect_mask(hgn::image_aspect_flag_bits::color)
                            .format(swapchain->image_format())
                            .create();
            if (not view) return akr::fail("Failed to recreate image view.");
            views.emplace_back(std::move(*view));
        }

        swapchain_ = std::move(*swapchain);
        images_    = std::move(*images);
        views_     = std::move(views);
        return true;
    }

    [[nodiscard]] auto swapchain() noexcept -> hgn::swapchain_khr& { return swapchain_; }

    [[nodiscard]] auto get_image(const std::uint32_t i) noexcept -> hgn::borrowed_image& {
        return images_[i];
    }

    [[nodiscard]] auto get_view(const std::uint32_t i) noexcept -> hgn::image_view& {
        return views_[i];
    }

    void begin_barrier(hgn::command_buffer& cmd, const std::uint32_t image_index) noexcept {
        cmd.get_image_memory_barrier_executor()
            .aspect_mask(hgn::image_aspect_flag_bits::color)
            .image(images_[image_index])
            .layout(hgn::image_layout::undefined, hgn::image_layout::color_attachment_optimal)
            .barrier();

        auto       aspect    = hgn::image_aspect_flag_bits::depth;
        const auto depth_fmt = depth_view_.format();

        if (depth_fmt == hgn::format::d32_sfloat_s8_uint or
            depth_fmt == hgn::format::d24_unorm_s8_uint)
            aspect |= hgn::image_aspect_flag_bits::stencil;

        cmd.get_image_memory_barrier_executor()
            .aspect_mask(aspect)
            .image(depth_img_)
            .layout(hgn::image_layout::undefined, hgn::image_layout::depth_attachment_optimal)
            .barrier();
    }

    void end_barrier(hgn::command_buffer& cmd, const std::uint32_t image_index) noexcept {
        cmd.get_image_memory_barrier_executor()
            .aspect_mask(hgn::image_aspect_flag_bits::color)
            .image(images_[image_index])
            .layout(hgn::image_layout::color_attachment_optimal, hgn::image_layout::present_src_khr)
            .barrier();
    }

    [[nodiscard]] auto next_image_index(hgn::semaphore& semaphore
    ) noexcept -> std::expected<std::uint32_t, hgn::result> {
        return swapchain_.acquire_next_image(semaphore).transform(
            [&](const std::uint32_t index) noexcept -> std::uint32_t {
                index_ = index;
                return index;
            }
        );
    }

    [[nodiscard]] auto current_image_index() const noexcept -> std::uint32_t { return index_; }

  private:
    display(
        hgn::swapchain_khr               swapchain,
        std::vector<hgn::borrowed_image> images,
        std::vector<hgn::image_view>     views
    ) noexcept
        : swapchain_{std::move(swapchain)}, images_{std::move(images)}, views_{std::move(views)} {}

    hgn::swapchain_khr               swapchain_;
    std::vector<hgn::borrowed_image> images_;
    std::vector<hgn::image_view>     views_;
    std::uint32_t                    index_{};
};
}  // namespace sui