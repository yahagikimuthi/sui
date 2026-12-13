#pragma once

#include <expected>
#include "akr/akr.hpp"
#include "kgm/window.hpp"
#include "use/context.hpp"
#include "use/renderer.hpp"

namespace use {
class engine2 final {
  public:
    [[nodiscard]] static auto create() noexcept -> std::expected<engine2, akr::error>;

  private:
    kgm::window win_;
    vk_context  vk_;
    renderer    renderer_;
};
}  // namespace use