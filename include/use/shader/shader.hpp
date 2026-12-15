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

        const auto std_vert_code = fread("../include/use/shader/binary/std_vert.spv");
        if (not std_vert_code)
            return akr::throw_logic("Failed to read standard vertex shader code.");

        const auto common_frag_code = fread("../include/use/shader/binary/common_frag.spv");
        if (not common_frag_code) return akr::throw_runtime("Failed to read fragment shader code.");

        auto comp = dev.create_shader(*fish_comp_code);
        if (not comp) return akr::throw_runtime("Failed to create compute shader.");

        auto fish = dev.create_shader(*fish_vert_code);
        if (not fish) return akr::throw_runtime("Failed to create fish vertex shader.");

        auto standard = dev.create_shader(*std_vert_code);
        if (not standard) return akr::throw_runtime("Failed to create standard vertex shader.");

        auto frag = dev.create_shader(*common_frag_code);
        if (not frag) return akr::throw_runtime("Failed to create fragment shader.");

        return shader_container{
            std::move(*comp), std::move(*fish), std::move(*standard), std::move(*frag)
        };
    }

    [[nodiscard]] auto compute() noexcept -> hgn::shader_module& { return comp_; }

    [[nodiscard]] auto fish_vert() noexcept -> hgn::shader_module& { return fish_vert_; }

    [[nodiscard]] auto standard_vert() noexcept -> hgn::shader_module& { return standard_vert_; }

    [[nodiscard]] auto frag() noexcept -> hgn::shader_module& { return frag_; }

  private:
    shader_container(
        hgn::shader_module comp,
        hgn::shader_module fish_vert,
        hgn::shader_module standard_vert,
        hgn::shader_module frag
    ) noexcept
        : comp_{std::move(comp)},
          fish_vert_{std::move(fish_vert)},
          standard_vert_{std::move(standard_vert)},
          frag_{std::move(frag)} {}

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

    hgn::shader_module comp_;
    hgn::shader_module fish_vert_;
    hgn::shader_module standard_vert_;
    hgn::shader_module frag_;
};
}  // namespace use