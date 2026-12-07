#pragma once

#include <utility>

#include <akr/akr.hpp>
#include <hgn/queue.hpp>
#include <hgn/sync.hpp>

#include "cmp/hardware.hpp"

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

  private:
    frame(hgn::fence fence, hgn::queue_family family, hgn::queue queue) noexcept
        : fence_{std::move(fence)}, family_{family}, queue_{queue} {}

    hgn::fence        fence_;
    hgn::queue_family family_;
    hgn::queue        queue_;
};
}  // namespace sj