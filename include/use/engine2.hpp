#pragma once

#include <expected>
#include <utility>

#include "akr/akr.hpp"
#include "kgm/kgm.hpp"
#include "kgm/window.hpp"
#include "use2/io/input.hpp"
#include "use2/renderer/renderer.hpp"
#include "use2/vk.hpp"

namespace use {
class engine2 final {
  public:
    [[nodiscard]] static auto create() noexcept -> std::expected<engine2, akr::error> {
        auto win = kgm::window_creator{}.extent(800, 600).title("No Title.").create();

        if (not win) return win.error().rethrow_runtime("Failed to create window.");

        auto vk = vk_context::create(*win);
        if (not vk) return vk.error().rethrow_runtime("Failed to create vulkan context.");

        auto render = renderer::create(*vk);
        if (not render) return render.error().rethrow_runtime("Failed to create renderer.");

        return engine2{std::move(*win), std::move(*vk), std::move(*render)};
    }

    void run() noexcept {
        while (win_.is_open()) {
            input_.update(win_);
            main_loop();
        }
    }

  private:
    engine2(kgm::window win, vk_context vk, renderer render) noexcept
        : win_{std::move(win)}, vk_{std::move(vk)}, renderer_{std::move(render)} {}

    void main_loop() noexcept {
        vk_.begin(win_.width(), win_.height());

        renderer_.render(vk_.command(), input_.calc_ubo(win_), input_.delta());

        vk_.end();
    }

    kgm::window win_;
    vk_context  vk_;
    renderer    renderer_;
    input       input_;
};
}  // namespace use