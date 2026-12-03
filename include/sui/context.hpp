#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <utility>

#include <akr/akr.hpp>
#include <hgn/allocator.hpp>
#include <hgn/command.hpp>
#include <hgn/device.hpp>
#include <hgn/enums.hpp>
#include <hgn/hgn.hpp>
#include <kgm/window.hpp>

#include "hgn/image.hpp"
#include "sui/command.hpp"
#include "sui/display.hpp"
#include "sui/frame.hpp"
#include "sui/hardware.hpp"
#include "sui/info.hpp"

namespace sui {
using namespace std::string_literals;

class rendering_system final {
  public:
    [[nodiscard]] static auto create(kgm::window& win
    ) noexcept -> std::expected<rendering_system, akr::error> {
        auto hard = hardware::create(win);
        if (not hard) return hard.error().rethrow_runtime("Failed to create hardware object.");

        auto frame = frame::create(*hard);
        if (not frame) return frame.error().rethrow_runtime("Failed to create frame object.");

        auto display = display::create(*hard, *frame);
        if (not display) return display.error().rethrow_runtime("Failed to create display object.");

        auto cmd = command::create(*hard, *frame);

        if (not cmd) return cmd.error().rethrow_runtime("Failed to create command object.");

        auto allocator =
            hgn::allocator_creator{}.instance(hard->instance()).device(hard->device()).create();
        if (not allocator) return akr::throw_runtime("Failed to create allocator.");

        return rendering_system{
            std::move(*hard), std::move(*display), std::move(*frame), std::move(*cmd)
        };
    }

    [[nodiscard]] auto begin(
        const std::uint32_t width,
        const std::uint32_t height,
        const std::uint8_t  r = 0,
        const std::uint8_t  g = 0,
        const std::uint8_t  b = 0,
        const std::uint8_t  a = 255
    ) noexcept -> std::expected<void, error> {
        return begin(width, height, std::nullopt, r, g, b, a);
    }

    [[nodiscard]] auto begin(
        const std::uint32_t width,
        const std::uint32_t height,
        hgn::image_view&    depth_view,
        const std::uint8_t  r = 0,
        const std::uint8_t  g = 0,
        const std::uint8_t  b = 0,
        const std::uint8_t  a = 255
    ) noexcept -> std::expected<void, error> {
        return begin(width, height, std::optional<hgn::image_view&>(depth_view), r, g, b, a);
    }

    void render(const std::uint32_t index_count, const std::uint32_t instance_count) noexcept {
        cmd_.buffer().draw_indexed(index_count, instance_count);
    }

    [[nodiscard]] auto end(const std::uint32_t width, const std::uint32_t height) noexcept
        -> std::expected<void, error> {
        cmd_.buffer().end_rendering();

        display_.end_barrier(cmd_.buffer(), image_index_);

        if (not cmd_.buffer().end())
            return make_error(error::others, "Failed to end command buffer.");

        if (not frame_.reset()) return make_error(error::others, "Failed to reset fence.");

        if (not frame_.submit(cmd_.buffer())) return make_error(error::others, "Failed to submit.");

        const auto res = frame_.present(image_index_, display_.swapchain());
        if (res) return {};

        const auto code = res.error();
        if (code != hgn::result::error_out_of_date_khr and code != hgn::result::suboptimal_khr)
            return make_error(error::others, "Failed to present.");

        return recreate(width, height);
    }

    [[nodiscard]] auto hard() noexcept -> hardware& { return hard_; }

    [[nodiscard]] auto display() noexcept -> display& { return display_; }

    [[nodiscard]] auto command() noexcept -> command& { return cmd_; }

    [[nodiscard]] auto frame() noexcept -> frame& { return frame_; }

  private:
    rendering_system(
        hardware hard, class display display, class frame frame, class command cmd
    ) noexcept
        : hard_{std::move(hard)},
          display_{std::move(display)},
          frame_{std::move(frame)},
          cmd_{std::move(cmd)} {}

    [[nodiscard]] auto begin(
        const std::uint32_t             width,
        const std::uint32_t             height,
        std::optional<hgn::image_view&> depth_view,
        const std::uint8_t              r = 0,
        const std::uint8_t              g = 0,
        const std::uint8_t              b = 0,
        const std::uint8_t              a = 255
    ) noexcept -> std::expected<void, error> {
        if (width == 0 or height == 0) return {};
        if (not frame_.wait()) {
            return make_error(error::others, "Failed to wait frame");
        }

        const auto index =
            display_.swapchain().acquire_next_image(frame_.image_available_semaphore());
        if (not index) {
            if (index.error() != hgn::result::error_out_of_date_khr and
                index.error() != hgn::result::suboptimal_khr)
                return make_error(error::others, "Failed to acquire next image.");

            return recreate(width, height);
        }

        image_index_ = *index;

        if (not cmd_.buffer().begin())
            return make_error(error::others, "Failed to begin command buffer.");

        display_.begin_barrier(cmd_.buffer(), image_index_);

        auto renderer = cmd_.buffer()
                            .get_begin_renderer()
                            .color_image_view(display_.get_view(image_index_))
                            .clear_color(
                                static_cast<float>(r) / 255.f,
                                static_cast<float>(g) / 255.f,
                                static_cast<float>(b) / 255.f,
                                static_cast<float>(a) / 255.f
                            )
                            .extent(display_.swapchain().width(), display_.swapchain().height());
        if (depth_view) renderer.depth_image_view(*depth_view);

        cmd_.buffer().set_viewport(
            static_cast<float>(display_.swapchain().width()),
            static_cast<float>(display_.swapchain().height())
        );
        cmd_.buffer().set_scissor(display_.swapchain().width(), display_.swapchain().height());
        return {};
    }

    [[nodiscard]] auto recreate(const std::uint32_t width, const std::uint32_t height) noexcept
        -> std::unexpected<error> {
        if (not hard_.device().wait_idle())
            return make_error(error::others, "Failed to wait device.");

        if (not frame_.recreate_sync(hard_.device()))
            return make_error(error::others, "Failed to recreate sync objects.");

        auto display = display_.recreate(hard_, frame_, width, height);
        if (not display)
            return make_error(
                error::others, "Failed to recreate display object because"s + display.error().what()
            );
        display_ = std::move(*display);
        return make_error(error::window_resized);
    }

    hardware      hard_;
    class display display_;
    class frame   frame_;
    class command cmd_;
    std::uint32_t image_index_{};
};
}  // namespace sui