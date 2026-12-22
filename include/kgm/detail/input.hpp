// This file is part of sui.

// Copyright © 2026 yahagikimuthi

// sui is free software: you can redistribute it and/or modify it under the terms of the GNU General
// Public License as published by the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.

// sui is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the
// implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General
// Public License for more details.

// You should have received a copy of the GNU General Public License along with sui; see the file
// COPYING. If not, see <https://www.gnu.org/licenses/>.

#pragma once

#include <array>
#include <cstddef>

#include <glm/glm.hpp>

#include "kgm/enums.hpp"

namespace kgm::detail {
template <auto N>
    requires std::is_scoped_enum_v<decltype(N)>
class button_input final {
    using E                    = decltype(N);
    static constexpr auto size = static_cast<std::size_t>(N);

  public:
    button_input() noexcept = default;

    void update() noexcept {
        previous_ = current_;
        current_  = next_;
    }

    [[nodiscard]] auto get_action(const E e_idx) const noexcept -> action {
        const auto idx = static_cast<std::size_t>(e_idx);
        if (current_[idx] and previous_[idx]) return action::repeat;
        if (current_[idx] and not previous_[idx]) return action::press;
        if (not current_[idx] and previous_[idx]) return action::release;
        return action::none;
    }

    void set(const E e_idx, int act) noexcept {
        const auto idx = static_cast<std::size_t>(e_idx);
        if (act == GLFW_PRESS)
            next_[idx] = true;
        else if (act == GLFW_RELEASE)
            next_[idx] = false;
    }

  private:
    std::array<bool, size> next_{};
    std::array<bool, size> current_{};
    std::array<bool, size> previous_{};
};

struct input final {
    void update() noexcept {
        keys.update();
        mouse_buttons.update();
    }

    button_input<key::last>          keys;
    button_input<mouse_button::last> mouse_buttons;
    glm::vec2                        cursor{};
};
}  // namespace kgm::detail