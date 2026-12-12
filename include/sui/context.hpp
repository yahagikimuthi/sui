#pragma once

#include <expected>
#include <utility>

#include <akr/akr.hpp>
#include <hgn/allocator.hpp>
#include <hgn/command.hpp>
#include <hgn/device.hpp>
#include <hgn/enums.hpp>
#include <hgn/hgn.hpp>
#include <kgm/window.hpp>

#include "hgn/descriptor_pool.hpp"
#include "hgn/physical.hpp"
#include "hgn/queue.hpp"
#include "sui/command.hpp"
#include "sui/display.hpp"
#include "sui/frame.hpp"
#include "sui/hardware.hpp"

namespace sui {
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

        auto pool = hard->device().create_descriptor_pool(
            {hgn::descriptor_type::uniform_buffer, hgn::descriptor_type::storage_buffer}
        );
        if (not pool) return akr::throw_runtime("Failed to create descriptor set.");

        return rendering_system{
            std::move(*hard),
            std::move(*display),
            std::move(*frame),
            std::move(*cmd),
            std::move(*pool)
        };
    }

    [[nodiscard]] auto hard() noexcept -> hardware& { return hard_; }

    [[nodiscard]] auto physical() noexcept -> hgn::physical_device& { return hard_.physical(); }

    [[nodiscard]] auto device() noexcept -> hgn::device& { return hard_.device(); }

    [[nodiscard]] auto allocator() noexcept -> hgn::allocator& { return hard_.allocator(); }

    [[nodiscard]] auto display() noexcept -> display& { return display_; }

    [[nodiscard]] auto command() noexcept -> hgn::command_buffer& { return cmd_.buffer(); }

    [[nodiscard]] auto graphics_compute_queue() noexcept -> hgn::queue& {
        return frame_.graphics_compute_queue().queue();
    }

    [[nodiscard]] auto frame() noexcept -> frame& { return frame_; }

    [[nodiscard]] auto descriptor_pool() noexcept -> hgn::descriptor_pool& { return pool_; }

  private:
    rendering_system(
        hardware             hard,
        class display        display,
        class frame          frame,
        class command        cmd,
        hgn::descriptor_pool pool
    ) noexcept
        : hard_{std::move(hard)},
          display_{std::move(display)},
          frame_{std::move(frame)},
          cmd_{std::move(cmd)},
          pool_{std::move(pool)} {}

    hardware             hard_;
    class display        display_;
    class frame          frame_;
    class command        cmd_;
    hgn::descriptor_pool pool_;
};
}  // namespace sui