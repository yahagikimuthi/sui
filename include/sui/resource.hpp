#pragma once

#include <cstddef>
#include <utility>
#include <vector>

#include <hgn/buffer.hpp>
#include <hgn/descriptor.hpp>
#include <hgn/descriptor_pool.hpp>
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

  private:
    std::vector<R> resources_;
};

class resource_manager final {
  public:
    [[nodiscard]] auto push_buffer(hgn::buffer b) noexcept -> buffer { return buffers_.push(b); }

    [[nodiscard]] auto get_buffer(const buffer e) noexcept -> hgn::buffer& {
        return buffers_.get(e);
    }

    [[nodiscard]] auto push_depth_image(hgn::image img) noexcept -> image {
        return depth_images_.push(img);
    }

    [[nodiscard]] auto get_depth_image(const image e) noexcept -> hgn::image& {
        return depth_images_.get(e);
    }

    [[nodiscard]] auto push_depth_view(hgn::image_view view) noexcept -> image_view {
        return depth_views_.push(view);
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
    mono_resource<hgn::image, image>                         depth_images_;
    mono_resource<hgn::image_view, image_view>               depth_views_;
    mono_resource<hgn::shader_module, shader>                shaders_;
    mono_resource<hgn::descriptor_set_layout, shader_layout> shader_layouts_;
    mono_resource<hgn::pipeline_layout, pipeline_layout>     pipe_layouts_;
    mono_resource<hgn::graphics_pipeline, graphics_pipeline> pipelines_;
    mono_resource<hgn::descriptor_pool, descriptor_pool>     descriptor_pools_;
    mono_resource<hgn::descriptor_set, descriptor_set>       descriptor_sets_;
    mono_resource<hgn::sampler, sampler>                     samplers_;
};
}  // namespace sui