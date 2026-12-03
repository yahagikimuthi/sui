#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <string_view>
#include <vector>

#include <akr/akr.hpp>
#include <hgn/descriptor.hpp>
#include <hgn/enums.hpp>
#include <hgn/rendering.hpp>

namespace sui {
enum class buffer : std::size_t {};
enum class shader : std::size_t {};
enum class shader_layout : std::size_t {};
enum class graphics_pipeline : std::size_t {};
enum class pipeline_layout : std::size_t {};
enum class descriptor_pool : std::size_t {};
enum class descriptor_set : std::size_t {};
enum class sampler : std::size_t {};
enum class depth_buffer : std::size_t {};

struct vertex_attribute_info final {
    std::uint32_t location;
    std::uint32_t offset;
    hgn::format   format;
};

struct pipeline_shader_binding final {
    enum shader                 shader;
    hgn::shader_stage_flag_bits flag;
};

struct graphics_pipeline_create_info final {
    std::uint32_t                        vertex_struct_size;
    std::vector<vertex_attribute_info>   vertex_attributes;
    pipeline_layout                      layout;
    std::vector<pipeline_shader_binding> shaders;
    std::optional<depth_buffer>          depth;
    bool                                 use_display;
};

struct push_constant_info final {
    std::uint32_t               offset;
    hgn::shader_stage_flag_bits stage_flags;
    std::uint32_t               size;
};

struct pipeline_layout_create_info final {
    std::vector<shader_layout>      layouts;
    std::vector<push_constant_info> push_constants;
};

struct shader_layout_binding final {
    std::uint32_t               binding;
    hgn::descriptor_type        type;
    hgn::shader_stage_flag_bits shader_stage;
};

struct descriptor_set_write_info final {
    std::uint32_t        binding;
    enum buffer          buffer;
    hgn::descriptor_type type;
};

struct descriptor_set_update_info final {
    descriptor_set                         set;
    std::vector<descriptor_set_write_info> writes;
};

struct depth_image_barrier_info final {
    depth_buffer      buffer;
    hgn::image_layout old_layout;
    hgn::image_layout new_layout;
};

enum class error : std::uint8_t { unknown, window_resized, others };

[[nodiscard]] constexpr auto make_error(const error e, std::string_view msg = {}) noexcept
    -> std::unexpected<error> {
    if (not msg.empty()) akr::notify(msg);
    return std::unexpected{e};
}
}  // namespace sui