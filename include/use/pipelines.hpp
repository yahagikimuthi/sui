#pragma once

#include "use/buffer.hpp"
#include "use/fish_renderer.hpp"
#include "use/shader/shader.hpp"
#include "use/standard_renderer.hpp"
#include "use/voids.hpp"

namespace use {
class pipeline_container final {
  public:
  private:
    shader_container  shaders_;
    buffer_container  buffers_;
    voids_system      voids_;
    fish_renderer     fish_;
    standard_renderer standard_;
};
}  // namespace use