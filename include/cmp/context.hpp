#pragma once

#include <expected>
#include <utility>

#include <akr/akr.hpp>

#include "cmp/command.hpp"
#include "cmp/frame.hpp"
#include "cmp/hardware.hpp"

namespace sj {
class context final {
  public:
    [[nodiscard]] static auto create() noexcept -> std::expected<context, akr::error> {
        auto hard = hardware::create();
        if (not hard) return hard.error().rethrow_runtime("Failed to create hadware.");

        auto frm = frame::create(*hard);
        if (not frm) return frm.error().rethrow_runtime("Failed to create frame.");

        auto cmd = command::create(*hard, *frm);
        if (not cmd) return cmd.error().rethrow_runtime("Failed to create command.");

        return context{std::move(*hard), std::move(*frm), std::move(*cmd)};
    }

  private:
    context(hardware hard, frame frame, command cmd) noexcept
        : hard_{std::move(hard)}, frame_{std::move(frame)}, cmd_{std::move(cmd)} {}

    hardware hard_;
    frame    frame_;
    command  cmd_;
};
}  // namespace sj