#pragma once

#include <expected>
#include <utility>

#include <akr/akr.hpp>
#include <kgm/kgm.hpp>
#include <kgm/window.hpp>

#include "sui/context.hpp"
#include "use/buffer.hpp"
#include "use/camera.hpp"
#include "use/pipeline.hpp"
#include "use/shadow.hpp"

namespace use {
class engine2 final {
  public:
    [[nodiscard]] static auto create() noexcept -> std::expected<engine2, akr::error> {
        auto win = kgm::window_creator{}.extent(800, 600).title("No Title").create();
        if (not win) return win.error().rethrow_runtime("Failed to create window.");

        auto rs = sui::rendering_system::create(*win);
        if (not rs) return rs.error().rethrow_runtime("Failed to create rendering system.");

        return engine2{std::move(*win), std::move(*rs)};
    }

  private:
    engine2(
        kgm::window win, sui::rendering_system rs, buffers buffers, shadow shadow, pipeline pipe
    ) noexcept
        : win_{std::move(win)},
          rs_{std::move(rs)},
          buffers_{std::move(buffers)},
          shadow_{std::move(shadow)},
          pipe_{std::move(pipe)} {}

    kgm::window           win_;
    input                 camera_;
    sui::rendering_system rs_;
    buffers               buffers_;
    shadow                shadow_;
    pipeline              pipe_;
};
}  // namespace use