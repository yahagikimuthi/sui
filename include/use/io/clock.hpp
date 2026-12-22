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

#include <chrono>

#include "use/io/fps.hpp"

namespace use {
class clock final {
  public:
    clock() noexcept
        : init_epoch_{std::chrono::duration_cast<std::chrono::duration<double>>(
                          std::chrono::steady_clock::now().time_since_epoch()
          )
                          .count()} {}

    auto tick() noexcept -> float {
        const auto now = std::chrono::steady_clock::now();
        const auto current_epoch =
            std::chrono::duration_cast<std::chrono::duration<double>>(now.time_since_epoch())
                .count();

        const auto time_from_init = static_cast<float>(current_epoch - init_epoch_);

        delta_   = time_from_init - current_;
        current_ = time_from_init;

        fps_.update(now);

        return current_;
    }

    [[nodiscard]] auto now() const noexcept -> float { return current_; }

    [[nodiscard]] auto delta_time() const noexcept -> float { return delta_; }

    [[nodiscard]] auto fps() const noexcept -> float { return fps_.get(); }

  private:
    double    init_epoch_;
    float     current_{};
    float     delta_{};
    class fps fps_;
};
}  // namespace use