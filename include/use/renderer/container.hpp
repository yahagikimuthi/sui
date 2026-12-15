#pragma once

#include <cstddef>
#include <inplace_vector>
#include <utility>

#include "hgn/compute.hpp"
#include "hgn/descriptor.hpp"
#include "hgn/rendering.hpp"

namespace use {
template <std::size_t N>
    requires(N > 0)
class descriptor final {
  public:
    descriptor(hgn::descriptor_set_layout layout) noexcept : layout_{std::move(layout)} {}

    void push(hgn::descriptor_set set) noexcept { sets_.emplace_back(set); }

    [[nodiscard]] auto layout() noexcept -> hgn::descriptor_set_layout& { return layout_; }

    [[nodiscard]] auto get() noexcept -> hgn::descriptor_set&
        requires(N == 1)
    {
        return sets_.front();
    }

    [[nodiscard]] auto get(const std::size_t i) noexcept -> hgn::descriptor_set&
        requires(N != 1)
    {
        return sets_[i];
    }

  private:
    hgn::descriptor_set_layout                  layout_;
    std::inplace_vector<hgn::descriptor_set, N> sets_;
};

template <typename PipelineType, std::size_t N>
class pipeline final {
  public:
    pipeline(hgn::pipeline_layout layout) noexcept : layout_{std::move(layout)} {}

    void push(PipelineType pipe) noexcept { pipes_.emplace_back(std::move(pipe)); }

    [[nodiscard]] auto layout() noexcept -> hgn::pipeline_layout& { return layout_; }

    [[nodiscard]] auto get() noexcept -> PipelineType&
        requires(N == 1)
    {
        return pipes_.front();
    }

    [[nodiscard]] auto get(const std::size_t i) noexcept -> PipelineType& { return pipes_[i]; }

  private:
    hgn::pipeline_layout                 layout_;
    std::inplace_vector<PipelineType, N> pipes_;
};

template <std::size_t N>
using compute_pipeline = pipeline<hgn::compute_pipeline, N>;
template <std::size_t N>
using graphics_pipeline = pipeline<hgn::graphics_pipeline, N>;
}  // namespace use