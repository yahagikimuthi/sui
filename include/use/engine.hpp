#pragma once

#include <array>
#include <expected>
#include <utility>

#include <akr/akr.hpp>
#include <kgm/kgm.hpp>
#include <kgm/window.hpp>

#include "hgn/enums.hpp"
#include "kgm/clock.hpp"
#include "sui/context.hpp"
#include "sui/frame.hpp"
#include "use/buffer.hpp"
#include "use/camera.hpp"
#include "use/mesh.hpp"
#include "use/pipeline.hpp"
#include "use/shadow.hpp"

namespace use {
class engine2 {
  public:
    [[nodiscard]] static auto create() noexcept -> std::expected<engine2, akr::error> {
        auto win = kgm::window_creator{}.extent(800, 600).title("No Title").create();
        if (not win) return win.error().rethrow_runtime("Failed to create window.");

        auto rs = sui::rendering_system::create(*win);
        if (not rs) return rs.error().rethrow_runtime("Failed to create rendering system.");

        auto buffer = buffers::create(*rs);
        if (not buffer) return buffer.error().rethrow_runtime("Failed to create buffers.");

        auto shadow_obj = shadow::create(*rs, buffer->uniform());
        if (not shadow_obj) return shadow_obj.error().rethrow_runtime("Failed to create shadow.");

        auto pipe = pipeline::create(
            *rs, buffer->uniform(), shadow_obj->depth_view(), shadow_obj->sampler()
        );
        if (not pipe) return pipe.error().rethrow_runtime("Failed to create pipeline.");

        return engine2{
            std::move(*win),
            std::move(*rs),
            std::move(*buffer),
            std::move(*shadow_obj),
            std::move(*pipe)
        };
    }

    void run() noexcept {
        while (win_.is_open()) {
            win_.poll_events();
            clock_.tick();
            input_.update(win_, clock_.delta_time());
            render_shadow();
        }
    }

  private:
    engine2(
        kgm::window win, sui::rendering_system rs, buffers buffers, shadow shadow, pipeline pipe
    ) noexcept
        : win_{std::move(win)},
          rs_{std::move(rs)},
          buffers_{std::move(buffers)},
          shadow_{std::move(shadow)},
          pipe_{std::move(pipe)} {}

    void main_loop() noexcept { input_.update(win_, clock_.delta_time()); }

    void render_shadow() noexcept {
        if (win_.width() == 0 or win_.height() == 0) return;
        if (not rs_.frame().wait()) akr::terminate("Failed to wait frame.");

        if (resize_) {
            if (not rs_.hard().device().wait_idle()) akr::terminate("Failed to wait device.");

            if (not rs_.frame().recreate_sync(rs_.hard().device()))
                akr::terminate("Failed to recreate sync.");

            if (not rs_.display().recreate(rs_.hard(), rs_.frame(), win_.width(), win_.height()))
                akr::terminate("Failed to recreate swapchain.");

            if (not shadow_.recreate(rs_))
                akr::terminate("Failed to recreate shadows depth buffer.");

            if (not pipe_.recreate(rs_))
                akr::terminate("Failed to recreate pipelines depth buffer.");

            resize_ = false;
        }

        const auto width  = rs_.display().swapchain().width();
        const auto height = rs_.display().swapchain().height();
        auto&      cmd    = rs_.command().buffer();
        if (not cmd.begin()) akr::terminate("Failed to begin command buffer.");

        cmd.get_begin_renderer()
            .depth_image_view(shadow_.depth_view())
            .extent(width, height)
            .begin();

        cmd.set_viewport(static_cast<float>(width), static_cast<float>(height));

        cmd.bind_vertex_buffer(buffers_.vertex());
        shadow_.bind(cmd);

        auto vertex_offset = 0u;
        auto first_index   = 0u;
        buffers_.vertex().reset();
        buffers_.uniform().reset();

        buffers_.vertex().cpy(floor_.vertices);
        buffers_.index().cpy(floor_.indices);
        cmd.draw_indexed(6, 1, first_index, vertex_offset);
        vertex_offset += 1;
        first_index += 6;

        cmd.end_rendering();
        shadow_.end_barrier(cmd);
        if (not cmd.end()) akr::terminate("Failed to end command buffer.");

        if (not rs_.frame().reset()) akr::terminate("Failed to reset frame.");

        if (not rs_.frame().submit(cmd)) akr::terminate("Failed to submit.");
    }

    void render() noexcept {
        if (win_.width() == 0 or win_.height() == 0) return;
        if (not rs_.frame().wait()) akr::terminate("Failed to wait frame.");

        const auto width  = rs_.display().swapchain().width();
        const auto height = rs_.display().swapchain().height();
        auto&      cmd    = rs_.command().buffer();
        if (not cmd.begin()) akr::terminate("Failed to begin command buffer.");

        const auto image_index =
            rs_.display().next_image_index(rs_.frame().image_available_semaphore());
        if (not image_index) {
            if (window_resized(image_index.error())) {
                resize_ = true;
                return;
            }
            akr::terminate("Failed to acquire next image index.");
        }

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
        pipe_.bind(cmd);

        // do rendering

        cmd.end_rendering();

        pipe_.end_barrier(rs_);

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
    shadow                shadow_;
    pipeline              pipe_;
    mesh                  floor_{create_floor()};
    std::array<mesh, 6>   box_{create_box()};
    bool                  resize_{false};
};
}  // namespace use