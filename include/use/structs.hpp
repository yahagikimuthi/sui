#pragma once

#include <cassert>

#include <hgn/allocator.hpp>
#include <hgn/buffer.hpp>
#include <hgn/command.hpp>
#include <hgn/descriptor.hpp>
#include <hgn/descriptor_pool.hpp>
#include <hgn/device.hpp>
#include <hgn/rendering.hpp>

#include "sui/detail/others.hpp"
#include "sui/info.hpp"
#include "sui/vertex.hpp"

struct buffers final {
    sui::buffer         vertex;
    sui::buffer         index;
    sui::buffer         uniform;
    sui::descriptor_set set;
};

struct shader final {
    sui::shader        vertex;
    sui::shader        fragment;
    sui::shader_layout layout;
};

struct pipeline final {
    struct shader          shader;
    sui::descriptor_pool   pool;
    sui::depth_buffer      depth;
    sui::pipeline_layout   layout;
    sui::graphics_pipeline pipe;
};

struct shadow final {
    sui::shader            shader;
    sui::shader_layout     shader_layout;
    sui::pipeline_layout   pipeline_layout;
    sui::descriptor_pool   pool;
    sui::descriptor_set    set;
    sui::graphics_pipeline pipe;
    sui::depth_buffer      depth;
    sui::sampler           sampler;
};

struct push_constants final {
    alignas(16) glm::mat4 model{1.f};
};

using sui::uv_vertex;                      // NOLINT
using sui::vertex;                         // NOLINT
using sui::detail::uniform_buffer_object;  // NOLINT