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
#include <expected>
#include <filesystem>
#include <ranges>
#include <system_error>

#include <happly.h>

#include "akr/akr.hpp"
#include "use/mesh.hpp"

namespace use {
[[nodiscard]] inline auto load_ply(const std::filesystem::path& path
) noexcept -> std::expected<vertex_vector, akr::error> {
    auto ec = std::error_code{};
    if (not std::filesystem::exists(path, ec) or not std::filesystem::is_regular_file(path, ec))
        return akr::throw_logic("Failed to open file.");

    auto ply_in = happly::PLYData{path};

    auto positions = ply_in.getVertexPositions();

    auto& vertex_elem = ply_in.getElement("vertex");
    assert(vertex_elem.hasProperty("nx"));
    auto nxs = vertex_elem.getProperty<float>("nx");
    auto nys = vertex_elem.getProperty<float>("ny");
    auto nzs = vertex_elem.getProperty<float>("nz");

    auto us = std::vector<float>{};
    us.reserve(positions.size());
    auto vs = std::vector<float>{};
    vs.reserve(positions.size());
    if (vertex_elem.hasProperty("u") and vertex_elem.hasProperty("v")) {
        us = vertex_elem.getProperty<float>("u");
        vs = vertex_elem.getProperty<float>("v");
    } else if (vertex_elem.hasProperty("s") and vertex_elem.hasProperty("t")) {
        us = vertex_elem.getProperty<float>("s");
        vs = vertex_elem.getProperty<float>("t");
    } else {
        return akr::throw_logic("Failed to fins uv.");
    }

#ifndef NDEBUG
    const auto n = positions.size();
    assert(nxs.size() == n);
    assert(nys.size() == n);
    assert(nzs.size() == n);
#endif

    auto polygon = vertex_vector{};
    polygon.reserve(positions.size());
    for (const auto& [pos, nx, ny, nz, u, v] : std::views::zip(positions, nxs, nys, nzs, us, vs)) {
        auto vert        = vertex{};
        vert.position[0] = static_cast<float>(pos[0]);
        vert.position[1] = static_cast<float>(pos[1]);
        vert.position[2] = static_cast<float>(pos[2]);

        vert.normal[0] = -nx;
        vert.normal[1] = -ny;
        vert.normal[2] = -nz;

        vert.uv[0] = u;
        vert.uv[1] = v;

        polygon.emplace_back(vert);
    }

    auto faces   = ply_in.getFaceIndices<std::uint32_t>();
    auto indices = std::vector<std::uint32_t>{};
    for (const auto& face : faces) {
        if (face.size() < 3) continue;

        for (auto i = 1uz; i + 1 < face.size(); ++i) {
            indices.emplace_back(face[0]);
            indices.emplace_back(face[i]);
            indices.emplace_back(face[i + 1]);
        }
    }
    polygon.indices(indices);

    return polygon;
}
}  // namespace use