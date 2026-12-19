#pragma once

#include <expected>
#include <random>
#include <utility>

#include "akr/akr.hpp"
#include "hgn/buffer.hpp"
#include "hgn/command.hpp"
#include "hgn/enums.hpp"
#include "use/renderer/buffer.hpp"
#include "use/renderer/container.hpp"
#include "use/renderer/descriptor.hpp"
#include "use/renderer/mesh_container.hpp"
#include "use/renderer/pipeline.hpp"
#include "use/shader/macro.h"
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

        auto rng    = std::mt19937{42};  // NOLINT
        auto x_dist = std::uniform_real_distribution<float>{-10, 10};
        auto y_dist = std::uniform_real_distribution<float>{0, 10};
        auto z_dist = std::uniform_real_distribution<float>{-10, 10};

        auto vxz_dist = std::uniform_real_distribution<float>{-10, 10};
        auto vy_dist  = std::uniform_real_distribution<float>{-5, 5};

        auto fishes = std::vector<fish>(FISH_COUNT);
        for (auto [i, fish] : std::views::enumerate(fishes)) {
            const auto x = x_dist(rng);
            const auto y = y_dist(rng);
            const auto z = z_dist(rng);
            fish.pos     = {x, y, z};

            const auto vx = vxz_dist(rng);
            const auto vy = vy_dist(rng);
            const auto vz = vxz_dist(rng);
            fish.vel      = {vx, vy, vz};
        }

        auto staging = vk.allocator()
                           .get_buffer_creator()
                           .size(sizeof(fish) * FISH_COUNT)
                           .flags(
                               hgn::allocation_create_flag_bits::host_access_sequential_write |
                               hgn::allocation_create_flag_bits::mapped
                           )
                           .usage(hgn::buffer_usage_flag_bits::transfer_src)
                           .memory_usage(hgn::memory_usage::none)
                           .create();
        if (not staging) return akr::throw_runtime("Failed to create staging buffer.");

        staging->cpy(fishes);

        auto& cmd = vk.command();
        if (not cmd.begin()) return akr::throw_runtime("Failed to begin command buffer.");

        cmd.cpy_buffer(*staging, buffers->storage(0));
        cmd.get_buffer_barrier_executor()
            .buffer(buffers->storage(0))
            .access_mask(hgn::access_flag_bits::transfer_write, hgn::access_flag_bits::shader_read)
            .barrier(
                hgn::pipeline_stage_flag_bits::transfer,
                hgn::pipeline_stage_flag_bits::compute_shader
            );

        if (not cmd.end()) return akr::throw_runtime("Failed to end command buffer.");

        if (not vk.compute_queue().get_submitter().command_buffer(cmd).submit())
            return akr::throw_runtime("Failed to submit.");

        if (not vk.compute_queue().wait_idle()) return akr::throw_runtime("Failed to wait queue");

        auto meshes = mesh_container::create(vk);
        if (not meshes) return meshes.error().rethrow_runtime("Failed to create mesh container.");

        auto descs = descriptor_container::create(vk, *buffers, *meshes);
        if (not descs) return descs.error().rethrow_runtime("Failed to create descriptors.");

        auto pipes = pipeline_container::create(vk, *descs, *shaders);
        if (not pipes) return pipes.error().rethrow_runtime("Failed to create pipelines.");

        return renderer{
            std::move(*shaders),
            std::move(*buffers),
            std::move(*descs),
            std::move(*pipes),
            std::move(*meshes)
        };
    }

    void render(
        vk_context& vk, const uniform_buffer_object& global_ubo, const float delta
    ) noexcept {
        auto& cmd = vk.command();
        buffers_.reset();

        // 魚のコンピュート
        auto set1 = std::array<hgn::descriptor_set, 1>{descs_.fish_comp().set(ping_pong_)};
        cmd.bind_descriptor_sets(
            pipes_.fish_comp().layout(), std::span{set1}, hgn::pipeline_bind_point::compute, 1
        );
        cmd.bind_pipeline(pipes_.fish_comp().pipe());
        cmd.push_constants(
            pipes_.fish_comp().layout(),
            hgn::shader_stage_flag_bits::compute,
            push_comp{.delta_time = delta}
        );
        cmd.dispatch((FISH_COUNT + 255) / 256, 1, 1);

        cmd.get_buffer_barrier_executor()
            .buffer(buffers_.storage(1 - ping_pong_))
            .access_mask(hgn::access_flag_bits::shader_write, hgn::access_flag_bits::shader_read)
            .barrier(
                hgn::pipeline_stage_flag_bits::compute_shader,
                hgn::pipeline_stage_flag_bits::vertex_shader
            );

        // 描画の開始、全体バインド
        vk.begin_render();
        cmd.bind_vertex_buffer(buffers_.vertex());
        cmd.bind_index_buffer(buffers_.index());
        auto first_index   = 0u;
        auto vertex_offset = 0u;

        // 魚の描画
        cmd.bind_pipeline(pipes_.fish_graphics().pipe());

        auto set2 = std::array{descs_.global().set(), descs_.fish_graphics().set(ping_pong_)};
        cmd.bind_descriptor_sets(
            pipes_.fish_graphics().layout(), std::span{set2}, hgn::pipeline_bind_point::graphics
        );
        buffers_.uniform().cpy(global_ubo);

        buffers_.vertex().cpy(meshes_.fish().as_vector());
        buffers_.index().cpy(meshes_.fish().indices());
        cmd.draw_indexed(
            static_cast<std::uint32_t>(meshes_.fish().indices().size()),
            FISH_COUNT,
            first_index,
            vertex_offset,
            0
        );

        first_index += static_cast<std::uint32_t>(meshes_.fish().indices().size());
        vertex_offset += static_cast<std::uint32_t>(meshes_.fish().size());

        // 床の描画
        cmd.bind_pipeline(pipes_.standard_graphics().pipe());

        set1 = std::array{descs_.global().set()};
        cmd.bind_descriptor_sets(
            pipes_.standard_graphics().layout(), std::span{set1}, hgn::pipeline_bind_point::graphics
        );

        auto& floor = meshes_.floor();
        buffers_.vertex().cpy(floor.as_vector());
        buffers_.index().cpy(floor.indices());
        cmd.push_constants(
            pipes_.standard_graphics().layout(), hgn::shader_stage_flag_bits::vertex, floor.model()
        );
        cmd.draw_indexed(
            static_cast<std::uint32_t>(floor.indices().size()), 1, first_index, vertex_offset
        );
        first_index += static_cast<std::uint32_t>(floor.indices().size());
        vertex_offset += static_cast<std::uint32_t>(floor.size());

        ping_pong_ = (1 + ping_pong_) % 2;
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
          meshes_{std::move(meshes)},
          descs_{std::move(descs)},
          pipes_{std::move(pipes)} {}

    shader_container     shaders_;
    buffer_container     buffers_;
    mesh_container       meshes_;
    descriptor_container descs_;
    pipeline_container   pipes_;
    std::uint32_t        ping_pong_{};
};
}  // namespace use