#pragma once

#include "sui/sui.hpp"
#include "use/structs.hpp"

[[nodiscard]] inline auto create_shadow(sui::engine& engine) noexcept -> shadow {
    auto img = *engine.create_depth_buffer();

    auto sampler = *engine.create_sampler();

    return shadow{.depth_img = img, .sampler = sampler};
}