#pragma once

#include <expected>
#include <utility>

#include "akr/akr.hpp"
#include "use/buffer.hpp"
#include "use/context.hpp"
#include "use/fish_renderer.hpp"
#include "use/shader/shader.hpp"
#include "use/standard_renderer.hpp"
#include "use/voids.hpp"

namespace use {
class renderer final {
  public:
    [[nodiscard]] static auto create(vk_context& ctx
    ) noexcept -> std::expected<renderer, akr::error> {
        auto shaders = shader_container::create(ctx.device());
        if (not shaders) return shaders.error().rethrow_runtime("Failed to create shaders.");
    }

  private:
    renderer(
        shader_container  shaders,
        buffer_container  buffers,
        voids_system      voids,
        fish_renderer     fish,
        standard_renderer standard
    ) noexcept
        : shaders_{std::move(shaders)},
          buffers_{std::move(buffers)},
          voids_{std::move(voids)},
          fish_{std::move(fish)},
          standard_{std::move(standard)} {}

    shader_container  shaders_;
    buffer_container  buffers_;
    voids_system      voids_;
    fish_renderer     fish_;
    standard_renderer standard_;
};
}  // namespace use