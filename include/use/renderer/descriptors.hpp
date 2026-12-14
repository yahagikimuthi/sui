#pragma once

#include <expected>
#include <utility>

#include "akr/akr.hpp"
#include "hgn/enums.hpp"
#include "use/shader/macro.h"
#include "use2/renderer/buffer.hpp"
#include "use2/renderer/descriptor.hpp"
#include "use2/vk.hpp"

namespace use {
class descriptor_container final {
  public:
    [[nodiscard]] static auto create(vk_context& vk, buffer_container& buffers) noexcept
        -> std::expected<descriptor_container, akr::error> {
        auto cam_layout = vk.device()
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

        auto cam_set = vk.descriptor_pool().get_descriptor_set(cam_desc.layout());
        if (not cam_set) return akr::throw_runtime("Failed to create descriptor set for camera.");
        cam_set->get_writer()
            .get_pusher()
            .binding(BINDING_CAMERA_UBO)
            .buffer(buffers.uniform())
            .type(hgn::descriptor_type::uniform_buffer)
            .push()
            .write();

        cam_desc.push(*cam_set);

        auto fish_layout =
            vk.device()
                .get_descriptor_set_layout_creator()
                .get_binding_pusher()
                .binding(BINDING_FISH_COMPUTE_IN)
                .shader_stage(
                    hgn::shader_stage_flag_bits::vertex | hgn::shader_stage_flag_bits::compute
                )
                .type(hgn::descriptor_type::storage_buffer)
                .push()
                .get_binding_pusher()
                .binding(BINDING_FISH_COMPUTE_OUT)
                .shader_stage(
                    hgn::shader_stage_flag_bits::vertex | hgn::shader_stage_flag_bits::compute
                )
                .type(hgn::descriptor_type::storage_buffer)
                .push()
                .create();
        if (not fish_layout)
            return akr::throw_runtime("Failed to create descriptor set layout for fish.");
        auto fish_desc = descriptor<2>{std::move(*fish_layout)};

        auto fish_set_1 = vk.descriptor_pool().get_descriptor_set(fish_desc.layout());
        auto fish_set_2 = vk.descriptor_pool().get_descriptor_set(fish_desc.layout());
        if (not fish_set_1 or not fish_set_2)
            return akr::throw_runtime("Failed to create descriptor set for fish.");

        fish_set_1->get_writer()
            .get_pusher()
            .binding(BINDING_FISH_COMPUTE_IN)
            .buffer(buffers.storage(0))
            .type(hgn::descriptor_type::storage_buffer)
            .push()
            .get_pusher()
            .binding(BINDING_FISH_COMPUTE_OUT)
            .buffer(buffers.storage(1))
            .type(hgn::descriptor_type::storage_buffer)
            .push()
            .write();
        fish_desc.push(*fish_set_1);

        fish_set_2->get_writer()
            .get_pusher()
            .binding(BINDING_FISH_COMPUTE_IN)
            .buffer(buffers.storage(1))
            .type(hgn::descriptor_type::storage_buffer)
            .push()
            .get_pusher()
            .binding(BINDING_FISH_COMPUTE_OUT)
            .buffer(buffers.storage(0))
            .type(hgn::descriptor_type::storage_buffer)
            .push()
            .write();
        fish_desc.push(*fish_set_2);

        return descriptor_container{std::move(cam_desc), std::move(fish_desc)};
    }

    [[nodiscard]] auto camera() noexcept -> descriptor<1>& { return camera_; }

    [[nodiscard]] auto fish() noexcept -> descriptor<2>& { return fish_; }

  private:
    descriptor_container(descriptor<1> camera, descriptor<2> fish) noexcept
        : camera_{std::move(camera)}, fish_{std::move(fish)} {}

    descriptor<1> camera_;
    descriptor<2> fish_;
};
}  // namespace use