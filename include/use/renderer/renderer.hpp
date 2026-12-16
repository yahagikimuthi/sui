#pragma once

#include <expected>
#include <utility>

#include "akr/akr.hpp"
#include "hgn/command.hpp"
#include "hgn/enums.hpp"
#include "use/renderer/buffer.hpp"
#include "use/renderer/container.hpp"
#include "use/renderer/descriptor.hpp"
#include "use/renderer/mesh_container.hpp"
#include "use/renderer/pipeline.hpp"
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

        auto descs = descriptor_container::create(vk, *buffers);
        if (not descs) return descs.error().rethrow_runtime("Failed to create descriptors.");

        auto pipes = pipeline_container::create(vk, *descs, *shaders);
        if (not pipes) return pipes.error().rethrow_runtime("Failed to create pipelines.");

        auto meshes = mesh_container::create();
        if (not meshes) return meshes.error().rethrow_runtime("Failed to create mesh container.");

        return renderer{
            std::move(*shaders),
            std::move(*buffers),
            std::move(*descs),
            std::move(*pipes),
            std::move(*meshes)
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

        auto first_index   = 0u;
        auto vertex_offset = 0u;

        cmd.bind_descriptor_set(
            pipes_.standard_rendering().layout(),
            descs_.global().set(),
            hgn::pipeline_bind_point::graphics
        );
        buffers_.uniform().cpy(global_ubo);

        cmd.bind_pipeline(pipes_.standard_rendering().pipe());

        auto& floor = meshes_.floor();
        buffers_.vertex().cpy(meshes_.floor().as_vector());
        buffers_.index().cpy(meshes_.floor().indices());
        cmd.push_constants(
            pipes_.standard_rendering().layout(), hgn::shader_stage_flag_bits::vertex, floor.model()
        );
        cmd.draw_indexed(
            static_cast<std::uint32_t>(floor.indices().size()), 1, first_index, vertex_offset
        );
        first_index += static_cast<std::uint32_t>(floor.indices().size());
        vertex_offset += static_cast<std::uint32_t>(floor.size());

        auto& fish = meshes_.fish();
        buffers_.vertex().cpy(fish.as_vector());
        buffers_.index().cpy(fish.indices());
        cmd.push_constants(
            pipes_.standard_rendering().layout(), hgn::shader_stage_flag_bits::vertex, fish.model()
        );
        cmd.draw_indexed(
            static_cast<std::uint32_t>(fish.indices().size()), 1, first_index, vertex_offset
        );
        first_index += static_cast<std::uint32_t>(fish.indices().size());
        vertex_offset += static_cast<std::uint32_t>(fish.size());
    }

  private:
    renderer(
        shader_container     shaders,
        buffer_container     buffers,
        descriptor_container descs,
        pipeline_container   pipes,
        mesh_container       meshes
    ) noexcept
        : shaders_{std::move(shaders)},
          buffers_{std::move(buffers)},
          descs_{std::move(descs)},
          pipes_{std::move(pipes)},
          meshes_{std::move(meshes)} {}

    shader_container     shaders_;
    buffer_container     buffers_;
    descriptor_container descs_;
    pipeline_container   pipes_;
    mesh_container       meshes_;
};
}  // namespace use