#pragma once

#include <expected>
#include <optional>
#include <ranges>
#include <utility>

#include <akr/akr.hpp>
#include <hgn/allocator.hpp>
#include <hgn/device.hpp>
#include <hgn/hgn.hpp>
#include <hgn/instance.hpp>
#include <hgn/physical.hpp>
#include <hgn/queue.hpp>
#include "hgn/enums.hpp"

namespace sj {
[[nodiscard]] inline auto find_queue_families(hgn::physical_device& physical
) noexcept -> std::optional<hgn::queue_family> {
    auto suitable =
        physical.get_queue_families() |
        std::views::filter([](hgn::queue_family& family) noexcept -> bool {
            return (family.flags() & hgn::queue_flag_bits::compute) != hgn::queue_flag_bits::none;
        });

    return not suitable.empty() ? std::optional{suitable.front()} : std::nullopt;
}

class hardware final {
  public:
    [[nodiscard]] static auto create() noexcept -> std::expected<hardware, akr::error> {
        auto instance = hgn::instance_creator{}
                            .app_name("sj")
                            .app_version(1, 0, 0)
                            .engine_name("no engine")
                            .engine_version(1, 0, 0)
#ifndef NDEBUG
                            .debug(true)
#endif
                            .create();
        if (not instance) return akr::throw_runtime("Failed to create instance.");

        auto physicals = instance->get_physicals();
        if (not physicals) return akr::throw_runtime("Failed to get physicals.");

        auto suitable_physical =
            *physicals | std::views::filter([](hgn::physical_device& physical) noexcept -> bool {
                return find_queue_families(physical).has_value();
            });
        if (suitable_physical.empty())
            return akr::throw_runtime("Failed to find having compute queue family physical device."
            );

        auto& physical = suitable_physical.front();

        auto family = *find_queue_families(physical);
        auto dev    = physical.create_device(family);
        if (not dev) return akr::throw_runtime("Failed to create device.");

        auto allocator = hgn::allocator_creator{}.instance(*instance).device(*dev).create();
        if (not allocator) return akr::throw_runtime("Failed to create allocator.");

        return hardware{std::move(*instance), physical, std::move(*dev), std::move(*allocator)};
    }

    [[nodiscard]] auto instance() noexcept -> hgn::instance& { return instance_; }

    [[nodiscard]] auto physical() noexcept -> hgn::physical_device& { return physical_; }

    [[nodiscard]] auto device() noexcept -> hgn::device& { return dev_; }

    [[nodiscard]] auto allocator() noexcept -> hgn::allocator& { return allocator_; }

  private:
    hardware(
        hgn::instance        instance,
        hgn::physical_device physical,
        hgn::device          dev,
        hgn::allocator       allocator
    ) noexcept
        : instance_{std::move(instance)},
          physical_{physical},
          dev_{std::move(dev)},
          allocator_{std::move(allocator)} {}

    hgn::instance        instance_;
    hgn::physical_device physical_;
    hgn::device          dev_;
    hgn::allocator       allocator_;
};
}  // namespace sj