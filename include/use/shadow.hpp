#pragma once

#include "sui/sui.hpp"
#include "use/structs.hpp"

[[nodiscard]] inline auto create_shadow(sui::engine& engine) noexcept -> shadow {
    auto img = *engine.create_depth_image(1024, 1024);

    auto view = *engine.create_depth_view(img);

    auto sampler = *engine.create_sampler();

    return shadow{.depth_img = img, .depth_view = view, .sampler = sampler};
}