// This file is part of sui.

// Copyright © 2026 yahagikimuthi

// sui is free software: you can redistribute it and/or modify it under the terms of the GNU
// General Public License as published by the Free Software Foundation, either version 3 of the
// License, or (at your option) any later version.

// sui is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even
// the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General
// Public License for more details.

// You should have received a copy of the GNU General Public License along with sui; see the
// file COPYING. If not, see <https://www.gnu.org/licenses/>.

#pragma once

#include <cassert>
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
    [[nodiscard]] static auto create(hgn::device& dev) noexcept -> shader_container {
        const auto sort_comp_code = fread("../include/use/shader/binary/sort_comp.spv");
        assert(sort_comp_code);

        const auto fish_comp_code = fread("../include/use/shader/binary/fish_comp.spv");
        assert(fish_comp_code);

        const auto fish_vert_code = fread("../include/use/shader/binary/fish_vert.spv");
        assert(fish_vert_code);

        const auto std_vert_code = fread("../include/use/shader/binary/std_vert.spv");
        assert(std_vert_code);

        const auto common_frag_code = fread("../include/use/shader/binary/common_frag.spv");
        assert(common_frag_code);

        auto sort_comp = dev.create_shader(*sort_comp_code);
        assert(sort_comp);

        auto fish_comp = dev.create_shader(*fish_comp_code);
        assert(fish_comp and "Failed to create fish compute shader.");

        auto fish_vert = dev.create_shader(*fish_vert_code);
        assert(fish_vert and "Failed to create fish vertex shader.");

        auto std_vert = dev.create_shader(*std_vert_code);
        assert(std_vert and "Failed to create standard vertex shader.");

        auto common_frag = dev.create_shader(*common_frag_code);
        assert(common_frag and "Failed to create common fragment shader.");

        return shader_container{
            std::move(*sort_comp),
            std::move(*fish_comp),
            std::move(*fish_vert),
            std::move(*std_vert),
            std::move(*common_frag)
        };
    }

    [[nodiscard]] auto sort_compute() noexcept -> hgn::shader_module& { return sort_comp_; }

    [[nodiscard]] auto fish_compute() noexcept -> hgn::shader_module& { return fish_comp_; }

    [[nodiscard]] auto fish_vert() noexcept -> hgn::shader_module& { return fish_vert_; }

    [[nodiscard]] auto standard_vert() noexcept -> hgn::shader_module& { return std_vert_; }

    [[nodiscard]] auto common_frag() noexcept -> hgn::shader_module& { return std_frag_; }

  private:
    shader_container(
        hgn::shader_module sort_comp,
        hgn::shader_module fish_comp,
        hgn::shader_module fish_vert,
        hgn::shader_module std_vert,
        hgn::shader_module std_frag
    ) noexcept
        : sort_comp_{std::move(sort_comp)},
          fish_comp_{std::move(fish_comp)},
          fish_vert_{std::move(fish_vert)},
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

    hgn::shader_module sort_comp_;
    hgn::shader_module fish_comp_;
    hgn::shader_module fish_vert_;
    hgn::shader_module std_vert_;
    hgn::shader_module std_frag_;
};
}  // namespace use