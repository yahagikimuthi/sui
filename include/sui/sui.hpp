#pragma once

#include <array>
#include <cassert>
#include <cstdint>
#include <expected>
#include <ranges>
#include <span>
#include <string_view>
#include <utility>

#include <akr/akr.hpp>
#include <hgn/buffer.hpp>
#include <hgn/descriptor.hpp>
#include <hgn/descriptor_pool.hpp>
#include <hgn/enums.hpp>
#include <hgn/image.hpp>
#include <hgn/rendering.hpp>
#include <kgm/enums.hpp>
#include <kgm/kgm.hpp>
#include <kgm/window.hpp>

#include "sui/context.hpp"
#include "sui/info.hpp"
#include "sui/resource.hpp"

namespace sui {
class engine final {
  public:
    [[nodiscard]] static auto create(
        const std::uint32_t width, const std::uint32_t height, const std::string_view title
    ) noexcept -> std::expected<engine, akr::error> {
        auto win = kgm::window_creator{}.extent(width, height).title(title).create();
        if (not win) return win.error().rethrow_runtime("Failed to create window.");

        auto rs = rendering_system::create(*win);
        if (not rs) return rs.error().rethrow_runtime("Failed to create rendering system.");

        return engine{std::move(*win), std::move(*rs)};
    }

    [[nodiscard]] auto is_open() noexcept -> bool { return win_.is_open(); }

    void poll_events() noexcept { win_.poll_events(); }

    [[nodiscard]] auto key_action(const kgm::key key) const noexcept -> kgm::action {
        return win_.key_action(key);
    }

    [[nodiscard]] auto cursor_input_mode() noexcept -> kgm::cursor {
        return win_.cursor_input_mode();
    }

    void cursor_input_mode(const kgm::cursor mode) noexcept { win_.cursor_input_mode(mode); }

    [[nodiscard]] auto cursor() const noexcept -> glm::vec2 { return win_.cursor(); }

    [[nodiscard]] auto width() const noexcept -> std::uint32_t { return win_.width(); }

    [[nodiscard]] auto height() const noexcept -> std::uint32_t { return win_.height(); }

    [[nodiscard]] auto create_buffer(
        const std::uint64_t size, const hgn::buffer_usage_flag_bits usage
    ) noexcept -> std::expected<buffer, hgn::result> {
        return rs_.hard()
            .allocator()
            .get_buffer_creator()
            .size(size)
            .usage(usage)
            .create()
            .transform([&](hgn::buffer b) noexcept -> buffer {
                return resource_.push_buffer(std::move(b));
            });
    }

    [[nodiscard]] auto create_pipeline_layout(const pipeline_layout_create_info& info
    ) noexcept -> std::expected<pipeline_layout, hgn::result> {
        auto creator = rs_.hard().device().get_pipeline_layout_creator();
        for (const auto& layout : info.layouts)
            creator.add_layout(resource_.get_shader_layout(layout));
        for (const auto& push_constant : info.push_constants)
            creator.get_push_constant_adder()
                .offset(push_constant.offset)
                .size(push_constant.size)
                .stage_flags(push_constant.stage_flags)
                .push();

        return creator.create().transform(
            [&](hgn::pipeline_layout layout) noexcept -> pipeline_layout {
                return resource_.push_pipeline_layout(std::move(layout));
            }
        );
    }

    [[nodiscard]] auto create_graphics_pipeline(const graphics_pipeline_create_info& info
    ) noexcept -> std::expected<graphics_pipeline, hgn::result> {
        auto creator = rs_.hard().device().get_graphics_pipeline_creator();
        creator.vertex_binding(info.vertex_struct_size);
        for (const auto& attribute : info.vertex_attributes) {
            creator.get_vertex_attribute_pusher()
                .location(attribute.location)
                .offset(attribute.offset)
                .format(attribute.format)
                .push();
        }

        if (info.use_display) creator.color_attachment(rs_.display().swapchain().image_format());
        if (info.depth) creator.depth_attachment(resource_.get_depth(*info.depth).view.format());

        creator.layout(resource_.get_pipeline_layout(info.layout));

        for (const auto& shader : info.shaders) {
            creator.shader(resource_.get_shader(shader.shader), shader.flag);
        }

        return creator.create().transform(
            [&](hgn::graphics_pipeline pipe) noexcept -> graphics_pipeline {
                return resource_.push_pipeline(std::move(pipe));
            }
        );
    }

    [[nodiscard]] auto create_shader(const std::span<const char> code
    ) noexcept -> std::expected<shader, hgn::result> {
        return rs_.hard().device().create_shader(code).transform(
            [&](hgn::shader_module module) noexcept -> shader {
                return resource_.push_shader(std::move(module));
            }
        );
    }

    [[nodiscard]] auto create_descriptor_pool(const std::span<const hgn::descriptor_type> types
    ) noexcept -> std::expected<descriptor_pool, hgn::result> {
        return rs_.hard().device().create_descriptor_pool(types).transform(
            [&](hgn::descriptor_pool pool) noexcept -> descriptor_pool {
                return resource_.push_descriptor_pool(std::move(pool));
            }
        );
    }

    [[nodiscard]] auto create_depth_buffer() noexcept -> std::expected<depth_buffer, hgn::result> {
        auto aligned_formats =
            std::array{
                hgn::format::d32_sfloat,
                hgn::format::d24_unorm_s8_uint,
                hgn::format::d32_sfloat_s8_uint
            } |
            std::views::filter([&](hgn::format fmt) noexcept -> bool {
                return rs_.hard().physical().is_supporting_depth_format(fmt);
            });
        assert(not aligned_formats.empty());
        const auto fmt = aligned_formats.front();

        auto img =
            rs_.hard()
                .allocator()
                .get_image_creator()
                .extent(rs_.display().swapchain().width(), rs_.display().swapchain().height())
                .format(fmt)
                .usage(
                    hgn::image_usage_flag_bits::depth_stencil_attachment |
                    hgn::image_usage_flag_bits::sampled
                )
                .create();
        if (not img) return std::unexpected{img.error()};

        auto view = rs_.hard()
                        .device()
                        .get_image_view_creator()
                        .image(*img)
                        .aspect_mask(hgn::image_aspect_flag_bits::depth)
                        .format(fmt)
                        .create();
        if (not view) return std::unexpected{view.error()};

        return resource_.push_depth(std::move(*img), std::move(*view));
    }

    [[nodiscard]] auto create_sampler() noexcept -> std::expected<sampler, hgn::result> {
        return rs_.hard().device().create_sampler().transform(
            [&](hgn::sampler sample) noexcept -> sampler {
                return resource_.push_sampler(std::move(sample));
            }
        );
    }

    [[nodiscard]] auto create_shader_layout(const std::span<const shader_layout_binding> bindings
    ) noexcept -> std::expected<shader_layout, hgn::result> {
        auto creator = rs_.hard().device().get_descriptor_set_layout_creator();
        for (const auto& binding : bindings) {
            creator.get_binding_pusher()
                .binding(binding.binding)
                .type(binding.type)
                .shader_stage(binding.shader_stage)
                .push();
        }
        return creator.create().transform(
            [&](hgn::descriptor_set_layout layout) noexcept -> shader_layout {
                return resource_.push_shader_layout(std::move(layout));
            }
        );
    }

    [[nodiscard]] auto get_descriptor_set(
        const descriptor_pool pool, const shader_layout layout
    ) noexcept -> std::expected<descriptor_set, hgn::result> {
        auto& real_pool = resource_.get_descriptor_pool(pool);
        return real_pool.get_descriptor_set(resource_.get_shader_layout(layout))
            .transform([&](hgn::descriptor_set set) noexcept -> descriptor_set {
                return resource_.push_descriptor_set(set);
            });
    }

    void update_descriptor_set(const descriptor_set_update_info& info) noexcept {
        auto writer = resource_.get_descriptor_set(info.set).get_writer();
        for (const auto& write : info.writes) {
            writer.get_pusher()
                .binding(write.binding)
                .buffer(resource_.get_buffer(write.buffer))
                .type(write.type)
                .push();
        }
        writer.write();
    }

    [[nodiscard]] auto begin(
        const std::uint8_t r, const std::uint8_t g, const std::uint8_t b, const std::uint8_t a
    ) noexcept -> bool {
        const auto result = rs_.begin(win_.width(), win_.height(), r, g, b, a);
        if (result) return true;
        if (result.error() != error::window_resized) return false;
        if (not rs_.hard().device().wait_idle()) return false;
        if (not resource_.recreate_depth(
                rs_.hard().allocator(),
                rs_.hard().device(),
                rs_.display().swapchain().width(),
                rs_.display().swapchain().height()
            ))
            return false;

        return rs_.begin(win_.width(), win_.height(), r, g, b, a).has_value();
    }

    void barrier_depth_buffer(const depth_image_barrier_info& info) noexcept {
        auto       aspect = hgn::image_aspect_flag_bits::depth;
        const auto fmt    = resource_.get_depth(info.buffer).view.format();
        if (fmt == hgn::format::d32_sfloat_s8_uint or fmt == hgn::format::d24_unorm_s8_uint)
            aspect |= hgn::image_aspect_flag_bits::stencil;

        rs_.command()
            .buffer()
            .get_image_memory_barrier_executor()
            .aspect_mask(aspect)
            .image(resource_.get_depth(info.buffer).img)
            .layout(info.old_layout, info.new_layout)
            .barrier();
    }

    void bind_vertex_buffer(buffer buffer) noexcept {
        rs_.command().buffer().bind_vertex_buffer(resource_.get_buffer(buffer));
    }

    void bind_index_buffer(buffer buffer) noexcept {
        rs_.command().buffer().bind_index_buffer(resource_.get_buffer(buffer));
    }

    void bind_pipeline(graphics_pipeline pipeline) noexcept {
        rs_.command().buffer().bind_pipeline(resource_.get_pipeline(pipeline));
    }

    void bind_descriptor_set(pipeline_layout layout, descriptor_set set) noexcept {
        rs_.command().buffer().bind_descriptor_set(
            resource_.get_pipeline_layout(layout), resource_.get_descriptor_set(set)
        );
    }

    template <typename T>
    void cpy(buffer b, const T& t) noexcept {
        resource_.get_buffer(b).cpy(t);
    }

    template <std::ranges::contiguous_range R>
    void cpy(buffer b, const R& range) noexcept {
        resource_.get_buffer(b).cpy(range);
    }

    void reset(buffer b) noexcept { resource_.get_buffer(b).reset(); }

    template <typename T>
    void push_constants(
        pipeline_layout layout, const hgn::shader_stage_flag_bits flag, const T& constant
    ) noexcept {
        rs_.command().buffer().push_constants(
            resource_.get_pipeline_layout(layout), flag, 0, sizeof(constant), constant
        );
    }

    void draw(
        const std::uint32_t index_count,
        const std::uint32_t instance_count,
        const std::uint32_t first_index,
        const std::uint32_t vertex_offset
    ) noexcept {
        rs_.command().buffer().draw_indexed(
            index_count, instance_count, first_index, vertex_offset
        );
    }

    [[nodiscard]] auto end() noexcept -> bool {
        const auto result = rs_.end(win_.width(), win_.height());
        if (result) return true;
        if (result.error() != error::window_resized) return true;
        if (not resource_.recreate_depth(
                rs_.hard().allocator(),
                rs_.hard().device(),
                rs_.display().swapchain().width(),
                rs_.display().swapchain().height()
            ))
            return false;

        return true;
    }

    [[nodiscard]] auto free() noexcept -> std::expected<void, hgn::result> {
        return rs_.hard().device().wait_idle();
    }

  private:
    engine(kgm::window win, rendering_system rs) noexcept
        : win_{std::move(win)}, rs_{std::move(rs)} {}

    kgm::window      win_;
    rendering_system rs_;
    resource_manager resource_;
};
}  // namespace sui