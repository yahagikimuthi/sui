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

#include <chrono>
#include <cstdint>

namespace use {
class fps final {
  public:
    fps() noexcept = default;

    void update(const std::chrono::steady_clock::time_point& now) noexcept {
        ++frame_count_;

        const auto time_since_update =
            std::chrono::duration_cast<std::chrono::duration<float>>(now - last_updated_).count();

        if (time_since_update < 1.f) return;

        current_      = static_cast<float>(frame_count_) / time_since_update;
        frame_count_  = 0;
        last_updated_ = now;
    }

    [[nodiscard]] auto get() const noexcept -> float { return current_; }

  private:
    std::chrono::steady_clock::time_point last_updated_{std::chrono::steady_clock::now()};
    float                                 current_{};
    std::uint32_t                         frame_count_{};
};
}  // namespace use