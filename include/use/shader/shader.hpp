// This file is part of sui.

// Copyright © 2026 yahagikimuthi

// sui is free software: you can redistribute it and/or modify it under the terms of the GNU General
// Public License as published by the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.

// sui is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the
// implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General
// Public License for more details.

// You should have received a copy of the GNU General Public License along with sui; see the file
// COPYING. If not, see <https://www.gnu.org/licenses/>.

#pragma once

#include <cassert>
#include <filesystem>
#include <fstream>
#include <ios>
#include <utility>
#include <vector>

#include <akr/akr.hpp>
#include <hgn/device.hpp>
#include <hgn/rendering.hpp>

namespace use {
class shader_container final {
  public:
    shader_container(hgn::device& dev) noexcept
        : hash_{create_shader(dev, "../include/use/shader/binary/hash_comp.spv")},
          sort_(create_shader(dev, "../include/use/shader/binary/sort_comp.spv")),
          fish_comp_{create_shader(dev, "../include/use/shader/binary/fish_comp.spv")},
          fish_vert_{create_shader(dev, "../include/use/shader/binary/fish_vert.spv")},
          std_vert_{create_shader(dev, "../include/use/shader/binary/std_vert.spv")},
          std_frag_{create_shader(dev, "../include/use/shader/binary/common_frag.spv")} {}

    [[nodiscard]] auto hash() noexcept -> hgn::shader_module& { return hash_; }

    [[nodiscard]] auto sort() noexcept -> hgn::shader_module& { return sort_; }

    [[nodiscard]] auto fish_compute() noexcept -> hgn::shader_module& { return fish_comp_; }

    [[nodiscard]] auto fish_vert() noexcept -> hgn::shader_module& { return fish_vert_; }

    [[nodiscard]] auto standard_vert() noexcept -> hgn::shader_module& { return std_vert_; }

    [[nodiscard]] auto common_frag() noexcept -> hgn::shader_module& { return std_frag_; }

  private:
    [[nodiscard]] static auto create_shader(
        hgn::device& dev, const std::filesystem::path& path
    ) noexcept -> hgn::shader_module {
        auto file = std::ifstream{path, std::ios::ate | std::ios::binary};
        assert(file);

        const auto size   = static_cast<std::int64_t>(file.tellg());
        auto       buffer = std::vector<char>(static_cast<std::size_t>(size));

        file.seekg(0);
        file.read(buffer.data(), size);
        file.close();

        auto shader = dev.create_shader(buffer);
        assert(shader);
        return *std::move(shader);
    }

    hgn::shader_module hash_;
    hgn::shader_module sort_;
    hgn::shader_module fish_comp_;
    hgn::shader_module fish_vert_;
    hgn::shader_module std_vert_;
    hgn::shader_module std_frag_;
};
}  // namespace use