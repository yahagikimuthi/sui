#pragma once

#include <expected>

#include "akr/akr.hpp"
#include "hgn/buffer.hpp"
#include "hgn/enums.hpp"
#include "hgn/image.hpp"
#include "use/renderer/buffer.hpp"
#include "use/renderer/container.hpp"
#include "use/renderer/mesh_container.hpp"
#include "use/shader/macro.h"
#include "use/vk.hpp"

namespace use {
class descriptor_container final {
  public:
    [[nodiscard]] static auto create(
        vk_context& vk, buffer_container& buffers, mesh_container& meshes
    ) noexcept -> std::expected<descriptor_container, akr::error> {
        auto global = create_global(vk, buffers.uniform(), meshes.sampler());
        if (not global)
            return global.error().rethrow_runtime("Failed to create global descriptors.");

        auto floor = create_floor(vk, meshes.white_image().view());
        if (not floor) return floor.error().rethrow_runtime("Failed to create floor descriptors.");

        auto fish_comp = create_fish_comp(vk, buffers);
        if (not fish_comp)
            return fish_comp.error().rethrow_runtime("Failed to create fish compute descriptors.");

        auto fish_graphics = create_fish_render(vk, buffers, meshes.fish_image().view());
        if (not fish_graphics)
            return fish_graphics.error().rethrow_runtime(
                "Failed to create fish graphics descriptors."
            );

        return descriptor_container{
            std::move(*global), std::move(*floor), std::move(*fish_comp), std::move(*fish_graphics)
        };
    }

    [[nodiscard]] auto global() noexcept -> descriptor<1>& { return global_; }

    [[nodiscard]] auto floor() noexcept -> descriptor<1>& { return floor_; }

    [[nodiscard]] auto fish_comp() noexcept -> descriptor<2>& { return fish_comp_; }

    [[nodiscard]] auto fish_graphics() noexcept -> descriptor<2>& { return fish_graphics_; }

  private:
    descriptor_container(
        descriptor<1> global,
        descriptor<1> floor,
        descriptor<2> fish_comp,
        descriptor<2> fish_graphics
    ) noexcept
        : global_{std::move(global)},
          floor_{std::move(floor)},
          fish_comp_{std::move(fish_comp)},
          fish_graphics_{std::move(fish_graphics)} {}

    [[nodiscard]] static auto create_global(
        vk_context& vk, hgn::buffer& uniform, hgn::sampler& sampler
    ) noexcept -> std::expected<descriptor<1>, akr::error> {
        auto layout = vk.device()
                          .get_descriptor_set_layout_creator()
                          .get_binding_pusher()
                          .binding(BINDING_GLOBAL_CAMERA)
                          .shader_stage(hgn::shader_stage_flag_bits::vertex)
                          .type(hgn::descriptor_type::uniform_buffer)
                          .push()
                          .get_binding_pusher()
                          .binding(BINDING_GLOBAL_SAMPLER)
                          .shader_stage(hgn::shader_stage_flag_bits::fragment)
                          .type(hgn::descriptor_type::sampler)
                          .push()
                          .create();
        if (not layout) return akr::throw_runtime("Failed to create descriptor set layout.");

        auto desc = descriptor<1>{std::move(*layout)};

        auto set = vk.descriptor_pool().get_descriptor_set(desc.layout());
        if (not set) return akr::throw_runtime("Failed to get descriptor set.");

        set->get_writer()
            .get_pusher()
            .binding(BINDING_GLOBAL_CAMERA)
            .type(hgn::descriptor_type::uniform_buffer)
            .buffer(uniform)
            .push()
            .get_pusher()
            .binding(BINDING_GLOBAL_SAMPLER)
            .type(hgn::descriptor_type::sampler)
            .sampler(sampler)
            .push()
            .write();

        desc.push(*set);

        return desc;
    }

    [[nodiscard]] static auto create_fish_comp(vk_context& vk, buffer_container& buffers) noexcept
        -> std::expected<descriptor<2>, akr::error> {
        auto layout = vk.device()
                          .get_descriptor_set_layout_creator()
                          .get_binding_pusher()
                          .binding(BINDING_MATERIAL_COMP_IN)
                          .shader_stage(hgn::shader_stage_flag_bits::compute)
                          .type(hgn::descriptor_type::storage_buffer)
                          .push()
                          .get_binding_pusher()
                          .binding(BINDING_MATERIAL_COMP_OUT)
                          .shader_stage(hgn::shader_stage_flag_bits::compute)
                          .type(hgn::descriptor_type::storage_buffer)
                          .push()
                          .create();
        if (not layout) return akr::throw_runtime("Failed to create descriptor set layout.");

        auto desc = descriptor<2>{std::move(*layout)};

        auto set1 = vk.descriptor_pool().get_descriptor_set(desc.layout());
        auto set2 = vk.descriptor_pool().get_descriptor_set(desc.layout());
        if (not set1 or not set2) return akr::throw_runtime("Failed to get descriptor set.");

        set1->get_writer()
            .get_pusher()
            .binding(BINDING_MATERIAL_COMP_IN)
            .type(hgn::descriptor_type::storage_buffer)
            .buffer(buffers.storage(0))
            .push()
            .get_pusher()
            .binding(BINDING_MATERIAL_COMP_OUT)
            .type(hgn::descriptor_type::storage_buffer)
            .buffer(buffers.storage(1))
            .push()
            .write();

        set2->get_writer()
            .get_pusher()
            .binding(BINDING_MATERIAL_COMP_IN)
            .type(hgn::descriptor_type::storage_buffer)
            .buffer(buffers.storage(1))
            .push()
            .get_pusher()
            .binding(BINDING_MATERIAL_COMP_OUT)
            .type(hgn::descriptor_type::storage_buffer)
            .buffer(buffers.storage(0))
            .push()
            .write();

        desc.push(*set1);
        desc.push(*set2);

        return desc;
    }

    [[nodiscard]] static auto create_fish_render(
        vk_context& vk, buffer_container& buffers, hgn::image_view& fish_view
    ) noexcept -> std::expected<descriptor<2>, akr::error> {
        auto layout = vk.device()
                          .get_descriptor_set_layout_creator()
                          .get_binding_pusher()
                          .binding(BINDING_MATERIAL_COMP_RESULT)
                          .shader_stage(hgn::shader_stage_flag_bits::vertex)
                          .type(hgn::descriptor_type::storage_buffer)
                          .push()
                          .get_binding_pusher()
                          .binding(BINDING_MATERIAL_TEXTURE)
                          .type(hgn::descriptor_type::sampled_image)
                          .shader_stage(hgn::shader_stage_flag_bits::fragment)
                          .push()
                          .create();
        if (not layout) return akr::throw_runtime("Failed to create descriptor set layout.");

        auto desc = descriptor<2>{std::move(*layout)};

        auto set1 = vk.descriptor_pool().get_descriptor_set(desc.layout());
        auto set2 = vk.descriptor_pool().get_descriptor_set(desc.layout());
        if (not set1 or not set2) return akr::throw_runtime("Failed to get descriptor set.");

        set1->get_writer()
            .get_pusher()
            .binding(BINDING_MATERIAL_COMP_RESULT)
            .type(hgn::descriptor_type::storage_buffer)
            .buffer(buffers.storage(1))
            .push()
            .get_pusher()
            .binding(BINDING_MATERIAL_TEXTURE)
            .type(hgn::descriptor_type::sampled_image)
            .image(fish_view)
            .push()
            .write();
        desc.push(*set1);

        set2->get_writer()
            .get_pusher()
            .binding(BINDING_MATERIAL_COMP_RESULT)
            .type(hgn::descriptor_type::storage_buffer)
            .buffer(buffers.storage(0))
            .push()
            .get_pusher()
            .binding(BINDING_MATERIAL_TEXTURE)
            .type(hgn::descriptor_type::sampled_image)
            .image(fish_view)
            .push()
            .write();
        desc.push(*set2);

        return desc;
    }

    [[nodiscard]] static auto create_floor(vk_context& vk, hgn::image_view& white_img) noexcept
        -> std::expected<descriptor<1>, akr::error> {
        auto layout = vk.device()
                          .get_descriptor_set_layout_creator()
                          .get_binding_pusher()
                          .binding(BINDING_MATERIAL_TEXTURE)
                          .type(hgn::descriptor_type::sampled_image)
                          .shader_stage(hgn::shader_stage_flag_bits::fragment)
                          .push()
                          .create();
        if (not layout) return akr::throw_runtime("Failed to create descriptor set layout");
        auto desc = descriptor<1>{std::move(*layout)};

        auto set = vk.descriptor_pool().get_descriptor_set(desc.layout());
        if (not set) return akr::throw_runtime("Failed to get descriptor set.");

        set->get_writer()
            .get_pusher()
            .binding(BINDING_MATERIAL_TEXTURE)
            .type(hgn::descriptor_type::sampled_image)
            .image(white_img)
            .push()
            .write();

        desc.push(*set);

        return desc;
    }

    descriptor<1> global_;
    descriptor<1> floor_;
    descriptor<2> fish_comp_;
    descriptor<2> fish_graphics_;
};
}  // namespace use