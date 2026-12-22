// This file is part of sui.

// Copyright © 2026 yahagikimuthi

// sui is free software: you can redistribute it and/or modify it under the terms of the GNU General
// Public License as published by the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.

// sui is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the
// implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General
// Public License for more details.

// You should have received a copy of the GNU General Public License along with sui; see the file
// COPYING. If not, see <https://www.gnu.org/licenses/>.

#pragma once

#include <cstddef>
#include <inplace_vector>
#include <utility>

#include "hgn/compute.hpp"
#include "hgn/descriptor.hpp"
#include "hgn/image.hpp"
#include "hgn/rendering.hpp"

namespace use {
template <std::size_t N>
    requires(N > 0)
class descriptor final {
  public:
    explicit descriptor(hgn::descriptor_set_layout layout) noexcept : layout_{std::move(layout)} {}

    void push(hgn::descriptor_set set) noexcept { sets_.emplace_back(set); }

    [[nodiscard]] auto layout() noexcept -> hgn::descriptor_set_layout& { return layout_; }

    [[nodiscard]] auto set() noexcept -> hgn::descriptor_set&
        requires(N == 1)
    {
        return sets_.front();
    }

    [[nodiscard]] auto set(const std::size_t i) noexcept -> hgn::descriptor_set& {
        return sets_[i];
    }

  private:
    hgn::descriptor_set_layout                  layout_;
    std::inplace_vector<hgn::descriptor_set, N> sets_;
};

template <typename PipelineType, std::size_t N>
class pipeline final {
  public:
    explicit pipeline(hgn::pipeline_layout layout) noexcept : layout_{std::move(layout)} {}

    void push(PipelineType pipe) noexcept { pipes_.emplace_back(std::move(pipe)); }

    [[nodiscard]] auto layout() noexcept -> hgn::pipeline_layout& { return layout_; }

    [[nodiscard]] auto pipe() noexcept -> PipelineType&
        requires(N == 1)
    {
        return pipes_.front();
    }

    [[nodiscard]] auto pipe(const std::size_t i) noexcept -> PipelineType& { return pipes_[i]; }

  private:
    hgn::pipeline_layout                 layout_;
    std::inplace_vector<PipelineType, N> pipes_;
};

template <std::size_t N>
class image final {
  public:
    image(hgn::image img) noexcept : img_{std::move(img)} {}

    void push(hgn::image_view view) noexcept { views_.emplace_back(std::move(view)); }

    [[nodiscard]] auto img() noexcept -> hgn::image& { return img_; }

    [[nodiscard]] auto view() noexcept -> hgn::image_view&
        requires(N == 1)
    {
        return views_.front();
    }

    [[nodiscard]] auto view(const std::size_t i) noexcept -> hgn::image_view& { return views_[i]; }

  private:
    hgn::image                              img_;
    std::inplace_vector<hgn::image_view, N> views_;
};

template <std::size_t N>
using compute_pipeline = pipeline<hgn::compute_pipeline, N>;
template <std::size_t N>
using graphics_pipeline = pipeline<hgn::graphics_pipeline, N>;
}  // namespace use