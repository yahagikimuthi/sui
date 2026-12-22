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

#include <cmath>

#include <glm/ext.hpp>
#include <glm/glm.hpp>

namespace use {
class camera final {
  public:
    camera() noexcept = default;

    [[nodiscard]] auto eye() noexcept -> glm::vec3& { return eye_; }
    [[nodiscard]] auto eye() const noexcept -> const glm::vec3& { return eye_; }

    [[nodiscard]] auto yaw_deg() noexcept -> float& { return yaw_deg_; }
    [[nodiscard]] auto yaw_deg() const noexcept -> const float& { return yaw_deg_; }

    [[nodiscard]] auto pitch_deg() noexcept -> float& { return pitch_deg_; }
    [[nodiscard]] auto pitch_deg() const noexcept -> const float& { return pitch_deg_; }

    [[nodiscard]] auto front() const noexcept -> glm::vec3 {
        const auto yaw   = glm::radians(yaw_deg_);
        const auto pitch = glm::radians(pitch_deg_);
        auto       f     = glm::vec3{};
        f[0]             = std::cos(yaw) * std::cos(pitch);
        f[1]             = std::sin(pitch);
        f[2]             = std::sin(yaw) * std::cos(pitch);
        return glm::normalize(f);
    }

    [[nodiscard]] auto calc_view() const noexcept -> glm::mat4 {
        return glm::lookAt(static_cast<glm::vec3>(eye_), eye_ + front(), glm::vec3{0.f, 1.f, 0.f});
    }

  private:
    glm::vec3 eye_{0.f, 0.f, 5.f};
    float     yaw_deg_{-90.f};
    float     pitch_deg_{};
};
}  // namespace use