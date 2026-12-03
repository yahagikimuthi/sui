#pragma once

#include <expected>
#include <utility>

#include <akr/akr.hpp>
#include <kgm/kgm.hpp>
#include <kgm/window.hpp>

#include "sui/context.hpp"

namespace sui {
class engine2 final {
  public:
    [[nodiscard]] static auto create() noexcept -> std::expected<engine2, akr::error> {
        auto win = kgm::window_creator{}.extent(800, 600).title("No Title").create();
        if (not win) return win.error().rethrow_runtime("Failed to create window.");

        auto rs = rendering_system::create(*win);
        if (not rs) return rs.error().rethrow_runtime("Failed to create rendering system.");

        return engine2{std::move(*win), std::move(*rs)};
    }

  private:
    engine2(kgm::window win, rendering_system rs) noexcept
        : win_{std::move(win)}, rs_{std::move(rs)} {}

    kgm::window      win_;
    rendering_system rs_;
};
}  // namespace sui