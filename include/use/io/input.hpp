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

#include <glm/ext.hpp>
#include <glm/glm.hpp>

#include <kgm/window.hpp>

#include "use/io/camera.hpp"
#include "use/io/clock.hpp"
#include "use/structs.hpp"

namespace use {
class input final {
  public:
    input() noexcept { camera_.eye()[1] = 5.f; }

    void update(kgm::window& win) noexcept {
        clock_.tick();
        const auto dt      = clock_.delta_time();
        const auto front   = camera_.front();
        const auto forward = glm::normalize(glm::vec3{front[0], 0.f, front[2]});
        const auto right = glm::normalize(glm::vec3{glm::cross(forward, glm::vec3{0.f, 1.f, 0.f})});

        constexpr auto cursor_sensitivity = 0.1f;
        const auto     dx                 = win.cursor()[0] - last_cursor_[0];
        const auto     dy                 = last_cursor_[1] - win.cursor()[1];
        camera_.yaw_deg() += dx * cursor_sensitivity;
        camera_.pitch_deg() += dy * cursor_sensitivity;
        camera_.pitch_deg() = std::clamp(camera_.pitch_deg(), -89.f, 89.f);

        const auto move = 10.f * dt;

        if (win.key_action(kgm::key::w) == kgm::action::repeat) {
            camera_.eye() += forward * move;
        }
        if (win.key_action(kgm::key::s) == kgm::action::repeat) {
            camera_.eye() -= forward * move;
        }
        if (win.key_action(kgm::key::d) == kgm::action::repeat) {
            camera_.eye() += right * move;
        }
        if (win.key_action(kgm::key::a) == kgm::action::repeat) {
            camera_.eye() -= right * move;
        }
        if (win.key_action(kgm::key::left_shift) == kgm::action::repeat) {
            camera_.eye()[1] -= move;
        }
        if (win.key_action(kgm::key::space) == kgm::action::repeat) {
            camera_.eye()[1] += move;
        }

        if (win.key_action(kgm::key::escape) == kgm::action::press) {
            if (win.cursor_input_mode() == kgm::cursor::disabled) {
                win.cursor_input_mode(kgm::cursor::normal);
            } else {
                win.cursor_input_mode(kgm::cursor::disabled);
            }
        }

        last_cursor_ = win.cursor();
    }

    [[nodiscard]] auto calc_ubo(const kgm::window& win) const noexcept -> uniform_buffer_object {
        const auto aspect = static_cast<float>(win.width()) / static_cast<float>(win.height());
        return {
            .view       = camera_.calc_view(),
            .proj       = glm::perspective(glm::radians(45.f), aspect, 0.1f, 300.f),
            .camera_pos = camera_.eye()
        };
    }

    [[nodiscard]] auto delta() const noexcept -> float { return clock_.delta_time(); }

    [[nodiscard]] auto fps() const noexcept -> float { return clock_.fps(); }

  private:
    glm::vec2 last_cursor_{};
    camera    camera_;
    clock     clock_;
};
}  // namespace use