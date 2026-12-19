#pragma once

#include <expected>
#include <filesystem>
#include <fstream>
#include <ios>
#include <optional>
#include <utility>
#include <vector>

#include <akr/akr.hpp>
#include <hgn/device.hpp>
#include <hgn/rendering.hpp>

namespace use {
class shader_container final {
  public:
    [[nodiscard]] static auto create(hgn::device& dev
    ) noexcept -> std::expected<shader_container, akr::error> {
        const auto fish_comp_code = fread("../include/use/shader/binary/fish_comp.spv");
        if (not fish_comp_code) return akr::throw_logic("Failed to read compute shader code.");

        const auto fish_vert_code = fread("../include/use/shader/binary/fish_vert.spv");
        if (not fish_vert_code) return akr::throw_logic("Failed to read fish vertex shader code.");

        const auto fish_frag_code = fread("../include/use/shader/binary/fish_frag.spv");
        if (not fish_frag_code)
            return akr::throw_logic("Failed to read fish fragment shader code.");

        const auto std_vert_code = fread("../include/use/shader/binary/std_vert.spv");
        if (not std_vert_code)
            return akr::throw_logic("Failed to read standard vertex shader code.");

        const auto std_frag_code = fread("../include/use/shader/binary/std_frag.spv");
        if (not std_frag_code)
            return akr::throw_runtime("Failed to read standard fragment shader code.");

        auto fish_comp = dev.create_shader(*fish_comp_code);
        if (not fish_comp) return akr::throw_runtime("Failed to create compute shader.");

        auto fish_vert = dev.create_shader(*fish_vert_code);
        if (not fish_vert) return akr::throw_runtime("Failed to create fish vertex shader.");

        auto fish_frag = dev.create_shader(*fish_frag_code);
        if (not fish_frag) return akr::throw_runtime("Failed to create fish fragment shader.");

        auto std_vert = dev.create_shader(*std_vert_code);
        if (not std_vert) return akr::throw_runtime("Failed to create standard vertex shader.");

        auto std_frag = dev.create_shader(*std_frag_code);
        if (not std_frag) return akr::throw_runtime("Failed to create standard fragment shader.");

        return shader_container{
            std::move(*fish_comp),
            std::move(*fish_vert),
            std::move(*fish_frag),
            std::move(*std_vert),
            std::move(*std_frag)
        };
    }

    [[nodiscard]] auto fish_compute() noexcept -> hgn::shader_module& { return fish_comp_; }

    [[nodiscard]] auto fish_vert() noexcept -> hgn::shader_module& { return fish_vert_; }

    [[nodiscard]] auto fish_frag() noexcept -> hgn::shader_module& { return fish_frag_; }

    [[nodiscard]] auto standard_vert() noexcept -> hgn::shader_module& { return std_vert_; }

    [[nodiscard]] auto standard_frag() noexcept -> hgn::shader_module& { return std_frag_; }

  private:
    shader_container(
        hgn::shader_module fish_comp,
        hgn::shader_module fish_vert,
        hgn::shader_module fish_frag,
        hgn::shader_module std_vert,
        hgn::shader_module std_frag
    ) noexcept
        : fish_comp_{std::move(fish_comp)},
          fish_vert_{std::move(fish_vert)},
          fish_frag_{std::move(fish_frag)},
          std_vert_{std::move(std_vert)},
          std_frag_{std::move(std_frag)} {}

    [[nodiscard]] static auto fread(const std::filesystem::path& path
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

    hgn::shader_module fish_comp_;
    hgn::shader_module fish_vert_;
    hgn::shader_module fish_frag_;
    hgn::shader_module std_vert_;
    hgn::shader_module std_frag_;
};
}  // namespace use