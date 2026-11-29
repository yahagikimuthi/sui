#pragma once

#include <vulkan/vulkan_core.h>
#include <cassert>
#include <expected>

#include <akr/akr.hpp>
#include <hgn/allocator.hpp>
#include <hgn/device.hpp>
#include <hgn/enums.hpp>

#include "hgn/descriptor.hpp"
#include "sui/info.hpp"
#include "sui/sui.hpp"
#include "use/structs.hpp"

[[nodiscard]] inline auto create_buffers(sui::engine& engine, pipeline& pipe) noexcept -> buffers {
    auto vertex = *engine.create_buffer(10000, hgn::buffer_usage_flag_bits::vertex);

    auto index = *engine.create_buffer(10000, hgn::buffer_usage_flag_bits::index);

    auto uniform = *engine.create_buffer(10000, hgn::buffer_usage_flag_bits::uniform);

    auto set  = *engine.get_descriptor_set(pipe.pool, pipe.shader.layout);
    auto info = sui::descriptor_set_update_info{};
    info.set  = set;
    info.writes.emplace_back(sui::descriptor_set_write_info{
        .binding = 0, .buffer = uniform, .type = hgn::descriptor_type::uniform_buffer
    });
    engine.update_descriptor_set(info);

    return buffers{.vertex = vertex, .index = index, .uniform = uniform, .set = set};
}