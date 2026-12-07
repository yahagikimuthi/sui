#pragma once

#include <expected>
#include <utility>

#include <akr/akr.hpp>
#include <hgn/command.hpp>
#include <hgn/enums.hpp>
#include <hgn/queue.hpp>
#include <hgn/sync.hpp>

#include "sj/hardware.hpp"

namespace sj {
class frame final {
  public:
    [[nodiscard]] static auto create(hardware& hard) noexcept -> std::expected<frame, akr::error> {
        auto& dev = hard.device();

        auto family = *find_queue_families(hard.physical());
        auto queue  = dev.get_queue(family);

        auto fence = dev.create_fence();
        if (not fence) return akr::throw_runtime("Failed to create fence.");

        return frame{std::move(*fence), family, queue};
    }

    [[nodiscard]] auto queue_family() noexcept -> hgn::queue_family& { return family_; }

    [[nodiscard]] auto submit(hgn::command_buffer& cmd
    ) noexcept -> std::expected<void, hgn::result> {
        return queue_.get_submitter().command_buffer(cmd).submit(fence_);
    }

    [[nodiscard]] auto wait() noexcept -> std::expected<void, hgn::result> { return fence_.wait(); }

    [[nodiscard]] auto reset() noexcept -> std::expected<void, hgn::result> {
        return fence_.reset();
    }

  private:
    frame(hgn::fence fence, hgn::queue_family family, hgn::queue queue) noexcept
        : fence_{std::move(fence)}, family_{family}, queue_{queue} {}

    hgn::fence        fence_;
    hgn::queue_family family_;
    hgn::queue        queue_;
};
}  // namespace sj