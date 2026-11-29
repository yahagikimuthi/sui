#pragma once

#include <cstddef>
#include <expected>
#include <ranges>
#include <utility>
#include <vector>

#include <hgn/allocator.hpp>
#include <hgn/buffer.hpp>
#include <hgn/descriptor.hpp>
#include <hgn/descriptor_pool.hpp>
#include <hgn/device.hpp>
#include <hgn/enums.hpp>
#include <hgn/image.hpp>
#include <hgn/rendering.hpp>

#include "sui/info.hpp"

namespace sui {
template <typename R, typename E>
class mono_resource final {
  public:
    mono_resource() noexcept = default;

    [[nodiscard]] auto push(R& resource) noexcept -> E {
        resources_.emplace_back(std::move(resource));
        return static_cast<E>(resources_.size() - 1);
    }

    [[nodiscard]] auto get(const E e) noexcept -> R& {
        return resources_[static_cast<std::size_t>(e)];
    }

    [[nodiscard]] auto empty() const noexcept -> bool { return resources_.empty(); }

    [[nodiscard]] auto size() const noexcept -> std::size_t { return resources_.size(); }

  private:
    std::vector<R> resources_;
};

class resource_manager final {
    struct depth final {
        hgn::image      img;
        hgn::image_view view;
    };

  public:
    [[nodiscard]] auto push_buffer(hgn::buffer b) noexcept -> buffer { return buffers_.push(b); }

    [[nodiscard]] auto get_buffer(const buffer e) noexcept -> hgn::buffer& {
        return buffers_.get(e);
    }

    [[nodiscard]] auto push_depth(hgn::image img, hgn::image_view view) noexcept -> depth_buffer {
        auto d = depth{.img = std::move(img), .view = std::move(view)};
        return depth_buffers_.push(d);
    }

    [[nodiscard]] auto get_depth(const depth_buffer e) noexcept -> depth& {
        return depth_buffers_.get(e);
    }

    [[nodiscard]] auto recreate_depth(
        hgn::allocator&     allocator,
        hgn::device&        dev,
        const std::uint32_t width,
        const std::uint32_t height
    ) noexcept -> std::expected<void, hgn::result> {
        if (depth_buffers_.empty()) return {};

        for (const auto i : std::views::indices(depth_buffers_.size() - 1)) {
            auto& olds    = depth_buffers_.get(static_cast<depth_buffer>(i));
            auto  new_img = allocator.get_image_creator()
                               .extent(width, height)
                               .format(olds.img.format())
                               .usage(olds.img.usage())
                               .create();
            if (not new_img) return std::unexpected{new_img.error()};
            olds.img = std::move(*new_img);

            auto new_view = dev.get_image_view_creator()
                                .image(olds.img)
                                .aspect_mask(olds.view.aspect_mask())
                                .format(olds.view.format())
                                .create();
            if (not new_view) return std::unexpected{new_view.error()};
            olds.view = std::move(*new_view);
        }

        return {};
    }

    [[nodiscard]] auto push_shader(hgn::shader_module module) noexcept -> shader {
        return shaders_.push(module);
    }

    [[nodiscard]] auto get_shader(const shader e) noexcept -> hgn::shader_module& {
        return shaders_.get(e);
    }

    [[nodiscard]] auto push_shader_layout(hgn::descriptor_set_layout layout
    ) noexcept -> shader_layout {
        return shader_layouts_.push(layout);
    }

    [[nodiscard]] auto get_shader_layout(const shader_layout e
    ) noexcept -> hgn::descriptor_set_layout& {
        return shader_layouts_.get(e);
    }

    [[nodiscard]] auto push_pipeline_layout(hgn::pipeline_layout layout
    ) noexcept -> pipeline_layout {
        return pipe_layouts_.push(layout);
    }

    [[nodiscard]] auto get_pipeline_layout(const pipeline_layout e
    ) noexcept -> hgn::pipeline_layout& {
        return pipe_layouts_.get(e);
    }

    [[nodiscard]] auto push_pipeline(hgn::graphics_pipeline pipeline
    ) noexcept -> graphics_pipeline {
        return pipelines_.push(pipeline);
    }

    [[nodiscard]] auto get_pipeline(const graphics_pipeline e) noexcept -> hgn::graphics_pipeline& {
        return pipelines_.get(e);
    }

    [[nodiscard]] auto push_descriptor_pool(hgn::descriptor_pool pool) noexcept -> descriptor_pool {
        return descriptor_pools_.push(pool);
    }

    [[nodiscard]] auto get_descriptor_pool(const descriptor_pool e
    ) noexcept -> hgn::descriptor_pool& {
        return descriptor_pools_.get(e);
    }

    [[nodiscard]] auto push_descriptor_set(hgn::descriptor_set set) noexcept -> descriptor_set {
        return descriptor_sets_.push(set);
    }

    [[nodiscard]] auto get_descriptor_set(const descriptor_set e) noexcept -> hgn::descriptor_set& {
        return descriptor_sets_.get(e);
    }

    [[nodiscard]] auto push_sampler(hgn::sampler sample) noexcept -> sampler {
        return samplers_.push(sample);
    }

  private:
    mono_resource<hgn::buffer, buffer>                       buffers_;
    mono_resource<depth, depth_buffer>                       depth_buffers_;
    mono_resource<hgn::shader_module, shader>                shaders_;
    mono_resource<hgn::descriptor_set_layout, shader_layout> shader_layouts_;
    mono_resource<hgn::pipeline_layout, pipeline_layout>     pipe_layouts_;
    mono_resource<hgn::graphics_pipeline, graphics_pipeline> pipelines_;
    mono_resource<hgn::descriptor_pool, descriptor_pool>     descriptor_pools_;
    mono_resource<hgn::descriptor_set, descriptor_set>       descriptor_sets_;
    mono_resource<hgn::sampler, sampler>                     samplers_;
};
}  // namespace sui