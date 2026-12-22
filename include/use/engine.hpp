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
#include <utility>

#include "akr/akr.hpp"
#include "kgm/kgm.hpp"
#include "kgm/window.hpp"
#include "use/io/input.hpp"
#include "use/renderer/renderer.hpp"
#include "use/vk.hpp"

namespace use {
class engine final {
  public:
    [[nodiscard]] static auto create() noexcept -> std::expected<engine, akr::error> {
        auto win = kgm::window_creator{}.extent(800, 600).title("No Title.").create();
        if (not win) return win.error().rethrow_runtime("Failed to create window.");

        auto vk = vk_context{*win};

        auto render = renderer::create(vk);
        if (not render) return render.error().rethrow_runtime("Failed to create renderer.");

        return engine{std::move(*win), std::move(vk), std::move(*render)};
    }

    void run() noexcept {
        while (win_.is_open()) {
            win_.poll_events();
            input_.update(win_);
            main_loop();
        }
    }

    void free() noexcept {
        if (not vk_.device().wait_idle()) akr::terminate("Failed to wait device.");
    }

  private:
    engine(kgm::window win, vk_context vk, renderer render) noexcept
        : win_{std::move(win)}, vk_{std::move(vk)}, renderer_{std::move(render)} {}

    void main_loop() noexcept {
        vk_.begin(win_.width(), win_.height());

        renderer_.render(vk_, input_.calc_ubo(win_), input_.delta());

        vk_.end();
    }

    kgm::window win_;
    vk_context  vk_;
    renderer    renderer_;
    input       input_;
};
}  // namespace use