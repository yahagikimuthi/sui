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
) noexcept -> std::expected<uv_vertex_vector, akr::error> {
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

    auto polygon = uv_vertex_vector{};
    polygon.reserve(positions.size());
    for (const auto& [pos, nx, ny, nz, u, v] : std::views::zip(positions, nxs, nys, nzs, us, vs)) {
        auto vertex        = uv_vertex{};
        vertex.position[0] = static_cast<float>(pos[0]);
        vertex.position[1] = static_cast<float>(pos[1]);
        vertex.position[2] = static_cast<float>(pos[2]);

        vertex.normal[0] = nx;
        vertex.normal[1] = ny;
        vertex.normal[2] = nz;

        vertex.uv[0] = u;
        vertex.uv[1] = v;

        polygon.emplace_back(vertex);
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