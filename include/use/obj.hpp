#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <ranges>
#include <vector>

#include <tobjw/tobjw.hpp>

#include "sui/color.hpp"
#include "sui/vertex.hpp"
#include "use/mesh.hpp"

namespace use {
[[nodiscard]] inline auto load_model(const std::filesystem::path& path) noexcept -> mesh {
    const auto obj_res = tobjw::load_obj(path);
    if (not obj_res) obj_res.error().panic();
    const auto& obj    = *obj_res;
    const auto& attrib = obj.attrib();
    const auto  shapes = obj.shapes();

    auto vertices = std::vector<sui::vertex>{};
    auto indices  = std::vector<std::uint32_t>{};

    for (const auto& shape : shapes) {
        auto index_offset = 0uz;

        for (const auto& fv : shape.mesh.num_face_vertices) {
            for (const auto v : std::views::indices(fv)) {
                const auto idx = shape.mesh.indices[index_offset + v];

                auto vertex = sui::vertex{};

                vertex.position = {
                    .x = attrib.vertices[3 * static_cast<std::size_t>(idx.vertex_index)],
                    .y = attrib.vertices[(3 * static_cast<std::size_t>(idx.vertex_index)) + 1],
                    .z = attrib.vertices[(3 * static_cast<std::size_t>(idx.vertex_index)) + 2]
                };

                if (idx.normal_index >= 0 and not attrib.normals.empty()) {
                    vertex.normal = {
                        .x = attrib.normals[3 * static_cast<std::size_t>(idx.normal_index)],
                        .y = attrib.normals[(3 * static_cast<std::size_t>(idx.normal_index)) + 1],
                        .z = attrib.normals[(3 * static_cast<std::size_t>(idx.normal_index)) + 2],
                    };
                } else {
                    vertex.normal = {.x = 0.f, .y = 1.f, .z = 0.f};
                }

                vertex.color = sui::white;

                vertices.emplace_back(vertex);
                indices.emplace_back(static_cast<std::uint32_t>(indices.size()));
            }

            index_offset += fv;
        }
    }

    return {.vertices = std::span<const sui::vertex>{vertices}, .indices = indices};
}
}  // namespace use