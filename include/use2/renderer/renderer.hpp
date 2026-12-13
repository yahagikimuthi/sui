#pragma once

#include <expected>
#include <utility>

#include "akr/akr.hpp"
#include "use/shader/shader.hpp"
#include "use2/renderer/boids.hpp"
#include "use2/renderer/buffer.hpp"
#include "use2/renderer/descriptor.hpp"
#include "use2/renderer/descriptors.hpp"
#include "use2/renderer/fish_renderer.hpp"
#include "use2/renderer/standard_renderer.hpp"
#include "use2/vk.hpp"

namespace use {
class renderer final {
  public:
    [[nodiscard]] static auto create(vk_context& ctx
    ) noexcept -> std::expected<renderer, akr::error> {
        auto shaders = shader_container::create(ctx.device());
        if (not shaders) return shaders.error().rethrow_runtime("Failed to create shaders.");

        auto buffers = buffer_container::create(ctx.allocator());
        if (not buffers) return buffers.error().rethrow_runtime("Failed to create buffers.");

        auto descriptors = descriptor_container::create(ctx, *buffers);
        if (not descriptors)
            return descriptors.error().rethrow_runtime("Failed to create descriptors.");

        auto voids = boids_system::create(ctx, shaders->compute(), *buffers);
        if (not voids) return voids.error().rethrow_runtime("Failed to create voids system.");

        auto fish = fish_renderer::create(ctx, *shaders, *descriptors);
        if (not fish) return fish.error().rethrow_runtime("Failed to create fish renderer.");

        auto standard = standard_renderer::create(ctx, *shaders, descriptors->camera().layout());
        if (not standard)
            return standard.error().rethrow_runtime("Failed to create standard renderer.");

        return renderer{
            std::move(*shaders),
            std::move(*buffers),
            std::move(*descriptors),
            std::move(*voids),
            std::move(*fish),
            std::move(*standard)
        };
    }

  private:
    renderer(
        shader_container     shaders,
        buffer_container     buffers,
        descriptor_container descriptors,
        boids_system         voids,
        fish_renderer        fish,
        standard_renderer    standard
    ) noexcept
        : shaders_{std::move(shaders)},
          buffers_{std::move(buffers)},
          descriptors_{std::move(descriptors)},
          voids_{std::move(voids)},
          fish_{std::move(fish)},
          standard_{std::move(standard)} {}

    shader_container     shaders_;
    buffer_container     buffers_;
    descriptor_container descriptors_;
    boids_system         voids_;
    fish_renderer        fish_;
    standard_renderer    standard_;
};
}  // namespace use