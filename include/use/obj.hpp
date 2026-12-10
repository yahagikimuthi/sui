#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <ranges>
#include <unordered_map>
#include <vector>

#include <tobjw/tiny_obj_loader.h>
#include "akr/akr.hpp"

#include "sui/vertex.hpp"
#include "use/mesh.hpp"

namespace use {
[[nodiscard]] inline auto load(const std::filesystem::path& path
) noexcept -> std::expected<mesh, akr::error> {
    auto reader_config = tinyobj::ObjReaderConfig{};
    auto reader        = tinyobj::ObjReader{};

    if (not reader.ParseFromFile(path.native())) {
        if (not reader.Error().empty()) return akr::throw_runtime(reader.Error());
    }
    if (not reader.Warning().empty()) return akr::throw_runtime(reader.Warning());

    const auto& attrib = reader.GetAttrib();
    const auto& shapes = reader.GetShapes();

    auto uniques = std::unordered_map<sui::vertex, std::uint32_t>{};
    auto out     = mesh{};

    for (const auto& shape : shapes) {
        auto idx_offset = 0uz;

        for (const auto& fv : shape.mesh.num_face_vertices) {
            for (const auto v : std::views::indices(fv)) {
                auto idx    = shape.mesh.indices[idx_offset + v];
                auto vertex = sui::vertex{};

                vertex.position.x =
                    attrib.vertices[(3 * static_cast<size_t>(idx.vertex_index)) + 0];
                vertex.position.y =
                    attrib.vertices[(3 * static_cast<size_t>(idx.vertex_index)) + 1];
                vertex.position.z =
                    attrib.vertices[(3 * static_cast<size_t>(idx.vertex_index)) + 2];

                if (idx.normal_index >= 0) {
                    vertex.normal.x =
                        attrib.normals[(3 * static_cast<size_t>(idx.normal_index)) + 0];
                    vertex.normal.y =
                        attrib.normals[(3 * static_cast<size_t>(idx.normal_index)) + 1];
                    vertex.normal.z =
                        attrib.normals[(3 * static_cast<size_t>(idx.normal_index)) + 2];
                }

                if (uniques.contains(vertex)) {
                    uniques[vertex] = static_cast<std::uint32_t>(out.vertices.size());
                    out.vertices.emplace_back(vertex);
                }
                out.indices.emplace_back(uniques[vertex]);
            }

            idx_offset += fv;
        }
    }

    return out;
}
}  // namespace use