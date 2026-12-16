#pragma once

#include <cassert>
#include <filesystem>
#include <optional>
#include <ranges>
#include <system_error>

#include <happly.h>

#include "use/mesh.hpp"
#include "use/structs.hpp"

namespace use {
[[nodiscard]] inline auto load_ply(const std::filesystem::path& path
) noexcept -> std::optional<vertex_vector> {
    auto ec = std::error_code{};
    if (not std::filesystem::exists(path, ec) or not std::filesystem::is_regular_file(path, ec))
        return std::nullopt;

    auto ply_in = happly::PLYData{path};

    auto positions = ply_in.getVertexPositions();

    auto& vertex_elem = ply_in.getElement("vertex");
    assert(vertex_elem.hasProperty("nx"));
    auto nxs = vertex_elem.getProperty<float>("nx");
    auto nys = vertex_elem.getProperty<float>("ny");
    auto nzs = vertex_elem.getProperty<float>("nz");

#ifndef NDEBUG
    const auto n = positions.size();
    assert(nxs.size() == n);
    assert(nys.size() == n);
    assert(nzs.size() == n);
#endif

    auto polygon = vertex_vector{};
    polygon.reserve(positions.size());
    for (const auto& [pos, nx, ny, nz] : std::views::zip(positions, nxs, nys, nzs)) {
        auto v        = vertex{};
        v.position[0] = static_cast<float>(pos[0]);
        v.position[1] = static_cast<float>(pos[1]);
        v.position[2] = static_cast<float>(pos[2]);

        v.normal[0] = nx;
        v.normal[1] = ny;
        v.normal[2] = nz;

        v.color = white;

        polygon.emplace_back(v);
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