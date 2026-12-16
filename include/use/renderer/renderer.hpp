#pragma once

#include <expected>
#include <utility>

#include "akr/akr.hpp"
#include "hgn/command.hpp"
#include "hgn/enums.hpp"
#include "use/renderer/buffer.hpp"
#include "use/renderer/container.hpp"
#include "use/renderer/fish_renderer.hpp"
#include "use/renderer/standard_renderer.hpp"
#include "use/shader/shader.hpp"
#include "use/structs.hpp"
#include "use/vk.hpp"

namespace use {
class renderer final {
  public:
    [[nodiscard]] static auto create(vk_context& vk
    ) noexcept -> std::expected<renderer, akr::error> {
        auto shaders = shader_container::create(vk.device());
        if (not shaders) return shaders.error().rethrow_runtime("Failed to create shaders.");

        auto buffers = buffer_container::create(vk.allocator());
        if (not buffers) return buffers.error().rethrow_runtime("Failed to create buffers.");

        auto global_desc_layout = vk.device()
                                      .get_descriptor_set_layout_creator()
                                      .get_binding_pusher()
                                      .binding(GLOBAL_BINDING)
                                      .shader_stage(hgn::shader_stage_flag_bits::vertex)
                                      .type(hgn::descriptor_type::uniform_buffer)
                                      .push()
                                      .create();
        if (not global_desc_layout)
            return akr::throw_runtime("Failed to create descriptor set layout.");
        auto global_desc = descriptor<1>{std::move(*global_desc_layout)};

        auto set = vk.descriptor_pool().get_descriptor_set(global_desc.layout());
        if (not set) return akr::throw_runtime("Failed to get global descriptor set.");
        set->get_writer()
            .get_pusher()
            .binding(GLOBAL_BINDING)
            .buffer(buffers->uniform())
            .type(hgn::descriptor_type::uniform_buffer)
            .push()
            .write();
        global_desc.push(*set);

        auto fish = fish_renderer::create(vk, *shaders, *buffers, global_desc.layout());
        if (not fish) return fish.error().rethrow_runtime("Failed to create fish renderer.");

        auto standard = standard_renderer::create(vk, *shaders, global_desc.layout());
        if (not standard)
            return standard.error().rethrow_runtime("Failed to create standard renderer.");

        return renderer{
            std::move(*shaders),
            std::move(*buffers),
            std::move(global_desc),
            std::move(*fish),
            std::move(*standard)
        };
    }

    void render(
        hgn::command_buffer&         cmd,
        const uniform_buffer_object& global_ubo,
        [[maybe_unused]] const float delta
    ) noexcept {
        buffers_.reset();
        cmd.bind_vertex_buffer(buffers_.vertex());
        cmd.bind_index_buffer(buffers_.index());
        cmd.bind_descriptor_set(
            standard_.layout(), global_desc_.get(), hgn::pipeline_bind_point::graphics
        );
        buffers_.uniform().cpy(global_ubo);
        standard_.render(cmd, buffers_);
    }

  private:
    renderer(
        shader_container  shaders,
        buffer_container  buffers,
        descriptor<1>     global_desc,
        fish_renderer     fish,
        standard_renderer standard
    ) noexcept
        : shaders_{std::move(shaders)},
          buffers_{std::move(buffers)},
          global_desc_{std::move(global_desc)},
          fish_{std::move(fish)},
          standard_{std::move(standard)} {}

    shader_container     shaders_;
    buffer_container     buffers_;
    descriptor<1>        global_desc_;
    descriptor<2>        fish_desc_;
    compute_pipeline<1>  fish_comp_;
    graphics_pipeline<1> fish_graphics_;
    graphics_pipeline<1> std_graphics_;
    fish_renderer        fish_;
    standard_renderer    standard_;
};
}  // namespace use