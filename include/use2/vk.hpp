#pragma once

#include <expected>
#include <ranges>
#include <vector>

#include <hgn/instance.hpp>
#include "akr/akr.hpp"
#include "hgn/allocator.hpp"
#include "hgn/command.hpp"
#include "hgn/descriptor_pool.hpp"
#include "hgn/device.hpp"
#include "hgn/enums.hpp"
#include "hgn/hgn.hpp"
#include "hgn/image.hpp"
#include "hgn/physical.hpp"
#include "hgn/queue.hpp"
#include "hgn/surface.hpp"
#include "hgn/swapchain.hpp"
#include "hgn/sync.hpp"
#include "kgm/kgm.hpp"
#include "kgm/window.hpp"

namespace use {
class vk_context final {
    struct queue_families final {
        hgn::queue_family graphics_compute;
        hgn::queue_family present;
    };

  public:
    [[nodiscard]] static auto create(kgm::window& win
    ) noexcept -> std::expected<vk_context, akr::error> {
        auto instance = hgn::instance_creator{}
                            .app_name("use")
                            .app_version(1, 0, 0)
                            .engine_name("No Engine")
                            .engine_version(1, 0, 0)
#ifndef NDEBUG
                            .debug(true)
#endif
                            .extensions(kgm::get_required_instance_extensions())
                            .create();
        if (not instance) return akr::throw_runtime("Failed to create instance.");

        auto surface = win.create_surface(*instance);
        if (not surface) return akr::throw_runtime("Failed to create surface.");

        auto physicals = instance->get_physicals();
        if (not physicals) return akr::throw_runtime("Failed to get physical devices.");

        auto suitable_physicals =
            *physicals | std::views::filter([&](hgn::physical_device& physical) noexcept -> bool {
                return find_queue_families(physical, *surface).has_value();
            });
        if (suitable_physicals.empty()) return akr::throw_runtime("Failed to find queue families.");

        auto& physical = suitable_physicals.front();
        auto  families = *find_queue_families(physical, *surface);

        auto dev = physical.create_device(families.graphics_compute, true);
        if (not dev) return akr::throw_runtime("Failed to create device.");

        auto allocator = hgn::allocator_creator{}.instance(*instance).device(*dev).create();
        if (not allocator) return akr::throw_runtime("Failed to create allocator.");

        auto graphics_compute = dev->get_queue(families.graphics_compute);
        auto present          = dev->get_queue(families.present);

        auto swapchain =
            dev->get_swapchain_creator(*surface)
                .extent(800, 600)
                .surface_format(hgn::format::b8g8r8a8_srgb, hgn::color_space_khr::srgb_nonlinear)
                .present_mode(hgn::present_mode_khr::mailbox)
                .queue_families(families.graphics_compute, families.present)
                .create();
        if (not swapchain) return akr::throw_runtime("Failed to create swapchain.");

        auto images = swapchain->get_images();
        if (not images) return akr::throw_runtime("Failed to get images from swapchain.");

        auto views = std::vector<hgn::image_view>{};
        views.reserve(images->size());
        for (auto& image : *images) {
            auto view = dev->get_image_view_creator()
                            .image(image)
                            .aspect_mask(hgn::image_aspect_flag_bits::color)
                            .format(swapchain->image_format())
                            .create();
            if (not view) return akr::throw_runtime("Failed to create image view.");
            views.emplace_back(std::move(*view));
        }

        auto aligned_formats =
            std::array{
                hgn::format::d32_sfloat,
                hgn::format::d24_unorm_s8_uint,
                hgn::format::d32_sfloat_s8_uint
            } |
            std::views::filter([&](hgn::format fmt) noexcept -> bool {
                return physical.is_supporting_depth_format(fmt);
            });
        if (not aligned_formats.empty())
            return akr::throw_runtime("Failed to find aligned depth format.");
        const auto depth_fmt = aligned_formats.front();
        auto       depth_img = allocator->get_image_creator()
                             .format(depth_fmt)
                             .extent(swapchain->extent())
                             .format(depth_fmt)
                             .usage(hgn::image_usage_flag_bits::depth_stencil_attachment)
                             .create();
        if (not depth_img) return akr::throw_runtime("Failed to create depth image.");

        auto depth_view = dev->get_image_view_creator()
                              .image(*depth_img)
                              .aspect_mask(hgn::image_aspect_flag_bits::depth)
                              .format(depth_fmt)
                              .create();
        if (not depth_view) return akr::throw_runtime("Failed to create depth view.");

        auto cmd_pool = dev->create_command_pool(families.graphics_compute);
        if (not cmd_pool) return akr::throw_runtime("Failed to create command pool.");

        auto cmd = cmd_pool->get_buffer();
        if (not cmd) return akr::throw_runtime("Failed to create command pool.");

        auto image_available = dev->create_semaphore();
        auto render_finished = dev->create_semaphore();
        if (not image_available or not render_finished)
            return akr::throw_runtime("Failed to create semaphore.");

        auto fence = dev->create_fence();
        if (not fence) return akr::throw_runtime("Failed to create fence.");

        auto desc_pool = dev->create_descriptor_pool(
            {hgn::descriptor_type::storage_buffer, hgn::descriptor_type::uniform_buffer}
        );
        if (not desc_pool) return akr::throw_runtime("Failed to create descriptor pool.");

        return vk_context{
            std::move(*instance),
            std::move(*surface),
            std::move(*dev),
            std::move(*allocator),
            families.graphics_compute,
            graphics_compute,
            families.present,
            present,
            std::move(*swapchain),
            std::move(*images),
            std::move(views),
            std::move(*depth_img),
            std::move(*depth_view),
            std::move(*cmd_pool),
            *cmd,
            std::move(*image_available),
            std::move(*render_finished),
            std::move(*fence),
            std::move(*desc_pool)
        };
    }

    [[nodiscard]] auto device() noexcept -> hgn::device& { return dev_; }

    [[nodiscard]] auto allocator() noexcept -> hgn::allocator& { return allocator_; }

    [[nodiscard]] auto command() noexcept -> hgn::command_buffer& { return cmd_; }

    [[nodiscard]] auto graphics_queue() noexcept -> hgn::queue& { return graphics_compute_; }

    [[nodiscard]] auto compute_queue() noexcept -> hgn::queue& { return graphics_compute_; }

    [[nodiscard]] auto descriptor_pool() noexcept -> hgn::descriptor_pool& { return desc_pool_; }

    [[nodiscard]] auto image_format() const noexcept -> hgn::format {
        return swapchain_.image_format();
    }

    [[nodiscard]] auto depth_format() const noexcept -> hgn::format { return depth_view_.format(); }

    [[nodiscard]] auto process_resize(
        const std::uint32_t width, const std::uint32_t height
    ) noexcept -> bool {
        if (not dev_.wait_idle()) return akr::fail("Failed to wait device.");

        auto swapchain =
            dev_.get_swapchain_creator(surface_)
                .extent(width, height)
                .surface_format(hgn::format::b8g8r8a8_srgb, hgn::color_space_khr::srgb_nonlinear)
                .present_mode(hgn::present_mode_khr::mailbox)
                .queue_families(graphics_compute_family_, present_family_)
                .old_swapchain(swapchain_)
                .create();
        if (not swapchain) return akr::fail("Failed to create swapchain.");

        swapchain_ = std::move(*swapchain);

        auto images = swapchain_.get_images();
        if (not images) return akr::fail("Failed to get images from swapchain.");

        auto views = std::vector<hgn::image_view>{};
        views.reserve(images->size());
        for (auto& image : *images) {
            auto view = dev_.get_image_view_creator()
                            .image(image)
                            .aspect_mask(hgn::image_aspect_flag_bits::color)
                            .format(swapchain_.image_format())
                            .create();
            if (not view) return akr::fail("Failed to create color image view.");
            views.emplace_back(std::move(*view));
        }
        views_ = std::move(views);

        auto depth_img = allocator_.get_image_creator()
                             .extent(swapchain_.extent())
                             .format(depth_img_.format())
                             .usage(depth_img_.usage())
                             .create();
        if (not depth_img) return akr::fail("Failed to create depth image.");
        depth_img_ = std::move(*depth_img);

        auto depth_view = dev_.get_image_view_creator()
                              .image(depth_img_)
                              .aspect_mask(depth_view_.aspect_mask())
                              .format(depth_view_.format())
                              .create();
        if (not depth_view) return akr::fail("Failed to create depth view.");
        depth_view_ = std::move(*depth_view);

        auto sem1 = dev_.create_semaphore();
        auto sem2 = dev_.create_semaphore();
        if (not sem1 or not sem2) return akr::fail("Failed to create semaphore.");
        image_available_ = std::move(*sem1);
        render_finished_ = std::move(*sem2);

        auto fen = dev_.create_fence();
        if (not fen) return akr::fail("Failed to create fence.");
        in_flight_ = std::move(*fen);

        return true;
    }

  private:
    vk_context(
        hgn::instance                    instance,
        hgn::surface_khr                 surface,
        hgn::device                      dev,
        hgn::allocator                   allocator,
        hgn::queue_family                graphics_compute_family,
        hgn::queue                       graphics_compute,
        hgn::queue_family                present_family,
        hgn::queue                       present,
        hgn::swapchain_khr               swapchain,
        std::vector<hgn::borrowed_image> images,
        std::vector<hgn::image_view>     views,
        hgn::image                       depth_img,
        hgn::image_view                  depth_view,
        hgn::command_pool                cmd_pool,
        hgn::command_buffer              cmd,
        hgn::semaphore                   image_available,
        hgn::semaphore                   render_finished,
        hgn::fence                       in_flight,
        hgn::descriptor_pool             desc_pool
    ) noexcept
        : instance_{std::move(instance)},
          surface_{std::move(surface)},
          dev_{std::move(dev)},
          allocator_{std::move(allocator)},
          graphics_compute_family_{graphics_compute_family},
          graphics_compute_{graphics_compute},
          present_family_{present_family},
          present_{present},
          swapchain_{std::move(swapchain)},
          images_{std::move(images)},
          views_{std::move(views)},
          depth_img_{std::move(depth_img)},
          depth_view_{std::move(depth_view)},
          cmd_pool_{std::move(cmd_pool)},
          cmd_{cmd},
          image_available_{std::move(image_available)},
          render_finished_{std::move(render_finished)},
          in_flight_{std::move(in_flight)},
          desc_pool_{std::move(desc_pool)} {}

    [[nodiscard]] static auto find_queue_families(
        hgn::physical_device& physical, hgn::surface_khr& surface
    ) noexcept -> std::optional<queue_families> {
        auto graphics_compute = std::optional<hgn::queue_family>{};
        auto present          = std::optional<hgn::queue_family>{};

        for (auto& family : physical.get_queue_families()) {
            if ((family.flags() & (hgn::queue_flag_bits::graphics | hgn::queue_flag_bits::compute)
                ) != hgn::queue_flag_bits::none)
                graphics_compute = family;

            const auto supporting = family.is_supporting_surface(surface);
            if (supporting and *supporting) present = family;
        }

        if (graphics_compute and present)
            return queue_families{.graphics_compute = *graphics_compute, .present = *present};
        return std::nullopt;
    }

    hgn::instance                    instance_;
    hgn::surface_khr                 surface_;
    hgn::device                      dev_;
    hgn::allocator                   allocator_;
    hgn::queue_family                graphics_compute_family_;
    hgn::queue                       graphics_compute_;
    hgn::queue_family                present_family_;
    hgn::queue                       present_;
    hgn::swapchain_khr               swapchain_;
    std::vector<hgn::borrowed_image> images_;
    std::vector<hgn::image_view>     views_;
    hgn::image                       depth_img_;
    hgn::image_view                  depth_view_;
    hgn::command_pool                cmd_pool_;
    hgn::command_buffer              cmd_;
    hgn::semaphore                   image_available_;
    hgn::semaphore                   render_finished_;
    hgn::fence                       in_flight_;
    hgn::descriptor_pool             desc_pool_;
};
}  // namespace use