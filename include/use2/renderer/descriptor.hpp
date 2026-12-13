#pragma once

#include <cstddef>
#include <inplace_vector>
#include <utility>

#include "hgn/descriptor.hpp"

namespace use {
template <std::size_t N = 1>
    requires(N > 0)
class descriptor final {
  public:
    descriptor(hgn::descriptor_set_layout layout) noexcept : layout_{std::move(layout)} {}

    void push(hgn::descriptor_set set) noexcept { sets_.emplace_back(set); }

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

    [[nodiscard]] auto layout() noexcept -> hgn::descriptor_set_layout& { return layout_; }

  private:
    hgn::descriptor_set_layout                  layout_;
    std::inplace_vector<hgn::descriptor_set, N> sets_;
};
}  // namespace use