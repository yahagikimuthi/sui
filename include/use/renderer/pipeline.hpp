#pragma once

#include <cstddef>
#include <inplace_vector>
#include <utility>

#include "hgn/rendering.hpp"

namespace use {
template <std::size_t N>
    requires(N > 0)
class graphics_pipeline final {
  public:
    graphics_pipeline(hgn::pipeline_layout layout) noexcept : layout_{std::move(layout)} {}

    void push(hgn::graphics_pipeline pipe) noexcept { pipes_.emplace_back(std::move(pipe)); }

    [[nodiscard]] auto get() noexcept -> hgn::graphics_pipeline&
        requires(N == 1)
    {
        return pipes_.front();
    }

    [[nodiscard]] auto get(const std::size_t i) noexcept -> hgn::graphics_pipeline& {
        return pipes_[i];
    }

    [[nodiscard]] auto layout() noexcept -> hgn::pipeline_layout& { return layout_; }

  private:
    hgn::pipeline_layout                           layout_;
    std::inplace_vector<hgn::graphics_pipeline, N> pipes_;
};
}  // namespace use