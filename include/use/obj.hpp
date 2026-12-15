#pragma once

#include <cassert>
#include <filesystem>
#include <optional>
#include <ranges>
#include <system_error>

#include <happly.h>

#include "use/mesh.hpp"
#include "use/vertex.hpp"

namespace use {
[[nodiscard]] inline auto load_ply(const std::filesystem::path& path
) noexcept -> std::optional<vertex_vector> {
    auto ec = std::error_code{};
    if (not std::filesystem::exists(path, ec) or not std::filesystem::is_regular_file(path, ec))
        return std::nullopt;

    auto ply_in = happly::PLYData{path};

    auto positions = ply_in.getVertexPositions();

    auto& vertex_elem = ply_in.getElement("vertex");
    auto  nxs         = vertex_elem.getProperty<float>("nx");
    auto  nys         = vertex_elem.getProperty<float>("ny");
    auto  nzs         = vertex_elem.getProperty<float>("nz");

    auto colors = ply_in.getVertexColors();

#ifndef NDEBUG
    const auto n = positions.size();
    assert(colors.size() == n);
    assert(nxs.size() == n);
    assert(nys.size() == n);
    assert(nzs.size() == n);
#endif

    auto polygon = vertex_vector{};
    polygon.reserve(positions.size());
    for (const auto& [pos, color, nx, ny, nz] : std::views::zip(positions, colors, nxs, nys, nzs)) {
        auto v        = vertex{};
        v.position[0] = static_cast<float>(pos[0]);
        v.position[1] = static_cast<float>(pos[1]);
        v.position[2] = static_cast<float>(pos[2]);

        v.normal[0] = nx;
        v.normal[1] = ny;
        v.normal[2] = nz;

        v.color[0] = color[0];
        v.color[1] = color[1];
        v.color[2] = color[2];
        v.color[3] = 255;
        polygon.emplace_back(v);
    }

    return polygon;
}
}  // namespace use