#pragma once

#include <expected>
#include <utility>

#include <akr/akr.hpp>
#include <kgm/kgm.hpp>
#include <kgm/window.hpp>

#include "hgn/enums.hpp"
#include "kgm/clock.hpp"
#include "kgm/enums.hpp"
#include "sui/context.hpp"
#include "sui/frame.hpp"
#include "use/buffer.hpp"
#include "use/compute.hpp"
#include "use/fish.hpp"
#include "use/input.hpp"
#include "use/mesh.hpp"
#include "use/pipeline.hpp"
#include "use/structs.hpp"

namespace use {
class engine {
  public:
    [[nodiscard]] static auto create() noexcept -> std::expected<engine, akr::error> {
        auto win = kgm::window_creator{}.extent(800, 600).title("No Title").create();
        if (not win) return win.error().rethrow_runtime("Failed to create window.");

        auto rs = sui::rendering_system::create(*win);
        if (not rs) return rs.error().rethrow_runtime("Failed to create rendering system.");

        auto buffer = buffers::create(*rs);
        if (not buffer) return buffer.error().rethrow_runtime("Failed to create buffers.");

        auto pipe = pipeline::create(*rs, buffer->uniform());
        if (not pipe) return pipe.error().rethrow_runtime("Failed to create pipeline.");

        auto computer = compute::create(*rs);
        if (not computer)
            return computer.error().rethrow_runtime("Failed to create compute pipeline.");

        auto fish = fish_pipeline::create(
            *rs,
            buffer->uniform(),
            computer->first_storage(),
            computer->second_storage(),
            pipe->depth_view().format()
        );
        if (not fish) return fish.error().rethrow_runtime("Failed to create fish pipeline.");

        return engine{
            std::move(*win),
            std::move(*rs),
            std::move(*buffer),
            std::move(*pipe),
            std::move(*fish),
            std::move(*computer)
        };
    }

    void run() noexcept {
        win_.cursor_input_mode(kgm::cursor::disabled);

        while (win_.is_open()) {
            win_.poll_events();
            clock_.tick();
            if (win_.width() == 0 or win_.height() == 0) return;
            input_.update(win_, clock_.delta_time());

            if (not rs_.frame().wait()) akr::terminate("Failed to wait frame.");
            render();
        }
    }

    void free() {
        if (not rs_.hard().device().wait_idle()) akr::terminate("Failed to wait device.");
    }

  private:
    engine(
        kgm::window           win,
        sui::rendering_system rs,
        buffers               buffers,
        pipeline              pipe,
        fish_pipeline         fish,
        compute               computer
    ) noexcept
        : win_{std::move(win)},
          rs_{std::move(rs)},
          buffers_{std::move(buffers)},
          pipe_{std::move(pipe)},
          computer_{std::move(computer)},
          fish_pipe_{std::move(fish)} {}

    void render() noexcept {
        if (resize_) {
            if (not rs_.hard().device().wait_idle()) akr::terminate("Failed to wait device.");
            if (not rs_.display().recreate(rs_.hard(), rs_.frame(), win_.width(), win_.height()))
                akr::terminate("Failed to recreate display.");
            if (not rs_.frame().recreate_sync(rs_.hard().device()))
                akr::terminate("Failed to recreate sync.");
            if (not pipe_.recreate(rs_)) akr::terminate("Failed to recreate graphics pipeline.");
            resize_ = false;
        }

        const auto width  = rs_.display().swapchain().width();
        const auto height = rs_.display().swapchain().height();
        const auto image_index =
            rs_.display().next_image_index(rs_.frame().image_available_semaphore());
        if (not image_index) {
            if (window_resized(image_index.error())) {
                resize_ = true;
                return;
            }
            akr::terminate("Failed to acquire next image index.");
        }

        auto& cmd = rs_.command().buffer();
        if (not cmd.begin()) akr::terminate("Failed to begin command buffer.");

        computer_.execute(cmd, clock_.delta_time());

        pipe_.begin_barrier(rs_);

        cmd.get_begin_renderer()
            .color_image_view(rs_.display().get_view(*image_index))
            .extent(width, height)
            .clear_color(0.541f, 0.761f, 0.867f, 1.f)
            .depth_image_view(pipe_.depth_view())
            .begin();

        cmd.set_viewport(static_cast<float>(width), static_cast<float>(height));
        cmd.set_scissor(width, height);

        cmd.bind_vertex_buffer(buffers_.vertex());
        cmd.bind_index_buffer(buffers_.index());

        fish_pipe_.bind(cmd);
        buffers_.reset();
        buffers_.uniform().cpy(input_.calc_ubo(win_));
        auto first_index   = 0u;
        auto vertex_offset = 0u;
        buffers_.vertex().cpy(fish_.vertices.get());
        buffers_.index().cpy(fish_.indices);
        cmd.draw_indexed(static_cast<std::uint32_t>(fish_.indices.size()), 1000);

        pipe_.bind(cmd);

        buffers_.vertex().cpy(floor_.vertices.get());
        buffers_.index().cpy(floor_.indices);
        cmd.push_constants(
            pipe_.layout(),
            hgn::shader_stage_flag_bits::vertex,
            push_constant{.model = floor_.vertices.model()}
        );
        cmd.draw_indexed(6, 1, first_index, vertex_offset);
        first_index += 6;
        vertex_offset += 4;

        cmd.end_rendering();

        pipeline::end_barrier(rs_);

        if (not cmd.end()) akr::terminate("Failed to end command buffer.");

        if (not rs_.frame().reset()) akr::terminate("Failed to reset frame.");
        if (not rs_.frame().submit(cmd)) akr::terminate("Failed to submit.");

        const auto res =
            rs_.frame().present(rs_.display().current_image_index(), rs_.display().swapchain());
        if (res) return;
        if (not window_resized(res.error())) akr::terminate("Failed to present.");

        resize_ = true;
    }

    [[nodiscard]] static auto window_resized(const hgn::result e) noexcept -> bool {
        return e == hgn::result::suboptimal_khr or e == hgn::result::error_out_of_date_khr;
    }

    kgm::window           win_;
    input                 input_;
    sui::clock            clock_;
    sui::rendering_system rs_;
    buffers               buffers_;
    pipeline              pipe_;
    mesh                  floor_{create_floor()};
    mesh                  fish_{};
    class compute         computer_;
    fish_pipeline         fish_pipe_;
    bool                  resize_{false};
};
}  // namespace use