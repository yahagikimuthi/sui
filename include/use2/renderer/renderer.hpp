#pragma once

#include <expected>
#include <utility>

#include "akr/akr.hpp"
#include "hgn/descriptor.hpp"
#include "hgn/enums.hpp"
#include "use/shader/macro.h"
#include "use/shader/shader.hpp"
#include "use2/renderer/boids.hpp"
#include "use2/renderer/buffer.hpp"
#include "use2/renderer/descriptor.hpp"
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

        auto cam_layout = ctx.device()
                              .get_descriptor_set_layout_creator()
                              .get_binding_pusher()
                              .binding(BINDING_CAMERA_UBO)
                              .shader_stage(hgn::shader_stage_flag_bits::vertex)
                              .type(hgn::descriptor_type::uniform_buffer)
                              .push()
                              .create();
        if (not cam_layout)
            return akr::throw_runtime("Failed to create descriptor set layout for camera.");
        auto cam_desc = descriptor{std::move(*cam_layout)};

        auto cam_set = ctx.descriptor_pool().get_descriptor_set(*cam_layout);
        if (not cam_set) return akr::throw_runtime("Failed to create descriptor set for camera.");
        cam_set->get_writer()
            .get_pusher()
            .binding(BINDING_CAMERA_UBO)
            .buffer(buffers->uniform())
            .type(hgn::descriptor_type::uniform_buffer)
            .push()
            .write();
        cam_desc.push(*cam_set);

        auto voids = boids_system::create(ctx, shaders->compute(), *buffers);
        if (not voids) return voids.error().rethrow_runtime("Failed to create voids system.");

        auto fish = fish_renderer::create(ctx, *shaders, *buffers);
        if (not fish) return fish.error().rethrow_runtime("Failed to create fish renderer.");

        auto standard = standard_renderer::create(ctx, *shaders, *cam_layout);
        if (not standard)
            return standard.error().rethrow_runtime("Failed to create standard renderer.");

        return renderer{
            std::move(*shaders),
            std::move(*buffers),
            std::move(cam_desc),
            std::move(*voids),
            std::move(*fish),
            std::move(*standard)
        };
    }

  private:
    renderer(
        shader_container  shaders,
        buffer_container  buffers,
        descriptor<>      camera_desc,
        boids_system      voids,
        fish_renderer     fish,
        standard_renderer standard
    ) noexcept
        : shaders_{std::move(shaders)},
          buffers_{std::move(buffers)},
          camera_desc_{std::move(camera_desc)},
          voids_{std::move(voids)},
          fish_{std::move(fish)},
          standard_{std::move(standard)} {}

    shader_container  shaders_;
    buffer_container  buffers_;
    descriptor<>      camera_desc_;
    boids_system      voids_;
    fish_renderer     fish_;
    standard_renderer standard_;
};
}  // namespace use