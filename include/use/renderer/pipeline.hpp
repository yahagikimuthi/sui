#pragma once

#include <concepts>
#include <cstddef>
#include <inplace_vector>
#include <utility>

#include "hgn/compute.hpp"
#include "hgn/rendering.hpp"

namespace use {
template <typename PipelineType, std::size_t N>
    requires(N > 0) and (std::same_as<PipelineType, hgn::graphics_pipeline> or
                         std::same_as<PipelineType, hgn::compute_pipeline>)
class pipeline final {
  public:
    pipeline(hgn::pipeline_layout layout) noexcept : layout_{std::move(layout)} {}

    void push(PipelineType pipe) noexcept { pipes_.emplace_back(std::move(pipe)); }

    [[nodiscard]] auto get() noexcept -> PipelineType&
        requires(N == 1)
    {
        return pipes_.front();
    }

    [[nodiscard]] auto get(const std::size_t i) noexcept -> PipelineType& { return pipes_[i]; }

    [[nodiscard]] auto layout() noexcept -> hgn::pipeline_layout& { return layout_; }

  private:
    hgn::pipeline_layout                 layout_;
    std::inplace_vector<PipelineType, N> pipes_;
};

template <std::size_t N>
using graphics_pipeline = pipeline<hgn::graphics_pipeline, N>;

template <std::size_t N>
using compute_pipeline = pipeline<hgn::compute_pipeline, N>;
}  // namespace use