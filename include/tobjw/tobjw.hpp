#pragma once

#include <expected>
#include <filesystem>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include <akr/akr.hpp>

#include "tobjw/tiny_obj_loader.h"

namespace tobjw {
class object final {
  public:
    object(
        const tinyobj::attrib_t&                attrib,
        const std::vector<tinyobj::shape_t>&    shapes,
        const std::vector<tinyobj::material_t>& materials
    ) noexcept
        : attrib_{attrib}, shapes_{shapes}, materials_{materials} {}

    object(
        tinyobj::attrib_t&&                attrib,
        std::vector<tinyobj::shape_t>&&    shapes,
        std::vector<tinyobj::material_t>&& materials
    ) noexcept
        : attrib_{std::move(attrib)},
          shapes_{std::move(shapes)},
          materials_{std::move(materials)} {}

    [[nodiscard]] auto attrib() const noexcept -> const tinyobj::attrib_t& { return attrib_; }

    [[nodiscard]] auto shapes() const noexcept -> std::span<const tinyobj::shape_t> {
        return shapes_;
    }

    [[nodiscard]] auto materials() const noexcept -> std::span<const tinyobj::material_t> {
        return materials_;
    }

  private:
    tinyobj::attrib_t                attrib_;
    std::vector<tinyobj::shape_t>    shapes_;
    std::vector<tinyobj::material_t> materials_;
};

[[nodiscard]] inline auto load_obj(const std::filesystem::path& path
) noexcept -> std::expected<object, akr::error> {
    auto attrib    = tinyobj::attrib_t{};
    auto shapes    = std::vector<tinyobj::shape_t>{};
    auto materials = std::vector<tinyobj::material_t>{};
    auto warn      = std::string{};
    auto err       = std::string{};
    if (not tinyobj::LoadObj(&attrib, &shapes, &materials, &warn, &err, path.c_str()))
        return akr::throw_logic(warn + err);

    return object{std::move(attrib), std::move(shapes), std::move(materials)};
}
}  // namespace tobjw