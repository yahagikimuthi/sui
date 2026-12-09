#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <fstream>
#include <ios>
#include <numeric>
#include <optional>
#include <utility>
#include <vector>

#include <akr/akr.hpp>

#include "hgn/buffer.hpp"
#include "hgn/compute.hpp"
#include "hgn/descriptor.hpp"
#include "hgn/descriptor_pool.hpp"
#include "hgn/enums.hpp"
#include "hgn/rendering.hpp"
#include "sj/context.hpp"

namespace cmp {
[[nodiscard]] inline auto read_file(const std::filesystem::path& path
) noexcept -> std::optional<std::vector<char>> {
    auto file = std::ifstream{path, std::ios::ate | std::ios::binary};

    if (not file.is_open()) return std::nullopt;

    const auto size   = static_cast<std::int64_t>(file.tellg());
    auto       buffer = std::vector<char>(static_cast<std::size_t>(size));

    file.seekg(0);
    file.read(buffer.data(), size);
    file.close();

    return buffer;
}

struct push_constant final {
    std::uint32_t size;
};

[[nodiscard]] inline auto calc_group_count(
    const std::uint32_t data_size, const std::uint32_t local_thread_count
) noexcept -> std::uint32_t {
    return (data_size + local_thread_count - 1) / local_thread_count;
}

class engine final {
    static constexpr auto data_size = 1000;

  public:
    [[nodiscard]] static auto create() noexcept -> std::expected<engine, akr::error> {
        auto ctx_res = sj::context::create();
        if (not ctx_res) return ctx_res.error().rethrow_runtime("Failed to create context.");
        auto& ctx = *ctx_res;
        auto& dev = ctx.hard().device();

        auto buffer = ctx.hard()
                          .allocator()
                          .get_buffer_creator()
                          .size(sizeof(float) * data_size)
                          .usage(hgn::buffer_usage_flag_bits::storage_buffer)
                          .create();
        if (not buffer) return akr::throw_runtime("Failed to create buffer.");

        const auto shader_code = read_file("../include/cmp/comp.spv");
        if (not shader_code) return akr::throw_logic("Failed to read shader file.");
        auto shader = dev.create_shader(*shader_code);
        if (not shader) return akr::throw_runtime("Failed to create shader module.");

        auto shader_layout = dev.get_descriptor_set_layout_creator()
                                 .get_binding_pusher()
                                 .binding(0)
                                 .type(hgn::descriptor_type::storage_buffer)
                                 .shader_stage(hgn::shader_stage_flag_bits::compute)
                                 .push()
                                 .create();
        if (not shader_layout) return akr::throw_runtime("Failed to create shader layout.");

        auto pool = dev.create_descriptor_pool({hgn::descriptor_type::storage_buffer});
        if (not pool) return akr::throw_runtime("Failed to create descriptor pool.");

        auto set = pool->get_descriptor_set(*shader_layout);
        if (not set) return akr::throw_runtime("Failed to get descriptor set.");

        set->get_writer()
            .get_pusher()
            .binding(0)
            .buffer(*buffer)
            .type(hgn::descriptor_type::storage_buffer)
            .push()
            .write();

        auto layout = dev.get_pipeline_layout_creator()
                          .add_layout(*shader_layout)
                          .get_push_constant_adder()
                          .size(sizeof(push_constant))
                          .stage_flags(hgn::shader_stage_flag_bits::compute)
                          .push()
                          .create();

        if (not layout) return akr::throw_runtime("Failed to create pipeline layout.");

        auto pipe = dev.create_compute_pipeline(*layout, *shader);
        if (not pipe) return akr::throw_runtime("Failed to create pipeline.");

        return engine{
            std::move(ctx),
            std::move(*buffer),
            std::move(*shader),
            std::move(*shader_layout),
            std::move(*pool),
            *set,
            std::move(*layout),
            std::move(*pipe)
        };
    }

    [[nodiscard]] auto execute() noexcept -> std::vector<float> {
        if (not ctx_.frame().wait()) akr::terminate("Failed to wait.");

        auto& cmd = ctx_.cmd().buffer();

        if (not cmd.begin()) akr::terminate("Failed to begin command buffer.");

        auto data = std::vector<float>(data_size);
        std::ranges::iota(data, 0);
        buffer_.cpy(data);

        cmd.bind_descriptor_set(layout_, set_, hgn::pipeline_bind_point::compute);
        cmd.bind_pipeline(pipe_);

        constexpr auto push = push_constant{.size = data_size};
        cmd.push_constants(layout_, hgn::shader_stage_flag_bits::compute, push);
        cmd.dispatch(calc_group_count(data_size, 64), 1, 1);

        if (not cmd.end()) akr::terminate("Failed to end command buffer.");

        if (not ctx_.frame().reset()) akr::terminate("Failed to wait.");
        if (not ctx_.frame().submit(cmd)) akr::terminate("Failed to submit.");
        if (not ctx_.frame().wait()) akr::terminate("Failed to wait.");

        return buffer_.to<std::vector<float>>();
    }

    void free() noexcept {
        if (ctx_.hard().device().wait_idle()) akr::terminate("Failed to wait device.");
    }

  private:
    engine(
        sj::context                ctx,
        hgn::buffer                buffer,
        hgn::shader_module         shader,
        hgn::descriptor_set_layout shader_layout,
        hgn::descriptor_pool       pool,
        hgn::descriptor_set        set,
        hgn::pipeline_layout       layout,
        hgn::compute_pipeline      pipe
    ) noexcept
        : ctx_{std::move(ctx)},
          buffer_{std::move(buffer)},
          shader_{std::move(shader)},
          shader_layout_{std::move(shader_layout)},
          pool_{std::move(pool)},
          set_{set},
          layout_{std::move(layout)},
          pipe_{std::move(pipe)} {}

    sj::context                ctx_;
    hgn::buffer                buffer_;
    hgn::shader_module         shader_;
    hgn::descriptor_set_layout shader_layout_;
    hgn::descriptor_pool       pool_;
    hgn::descriptor_set        set_;
    hgn::pipeline_layout       layout_;
    hgn::compute_pipeline      pipe_;
};
}  // namespace cmp