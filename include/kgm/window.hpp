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

#include <cassert>
#include <cstdint>
#include <expected>
#include <memory>
#include <utility>

#include <glm/glm.hpp>
#include <hgn/enums.hpp>
#include <hgn/instance.hpp>
#include <hgn/raw/raw.hpp>
#include <hgn/surface.hpp>

#include "kgm/detail/input.hpp"
#include "kgm/enums.hpp"
#include "kgm/raw/raw.hpp"

#include <GLFW/glfw3.h>

namespace kgm {
class window final {
  public:
    explicit window(
        raw::window& win, const std::uint32_t width, const std::uint32_t height
    ) noexcept
        : raw_{&win}, extent_{width, height} {
        glfwSetWindowUserPointer(&get(), this);

        glfwSetKeyCallback(
            &get(),
            [](raw::window*         ptr,
               int                  button,
               [[maybe_unused]] int scancode,
               int                  act,
               [[maybe_unused]] int mods) noexcept -> void {
                auto& self = *static_cast<window*>(glfwGetWindowUserPointer(ptr));
                self.input_.keys.set(static_cast<key>(button), act);
            }
        );

        glfwSetWindowSizeCallback(&get(), [](raw::window* ptr, int w, int h) noexcept -> void {
            auto& self      = *static_cast<window*>(glfwGetWindowUserPointer(ptr));
            self.extent_[0] = static_cast<std::uint32_t>(w);
            self.extent_[1] = static_cast<std::uint32_t>(h);
        });

        glfwSetCursorPosCallback(&get(), [](raw::window* ptr, double x, double y) noexcept -> void {
            auto& self         = *static_cast<window*>(glfwGetWindowUserPointer(ptr));
            self.input_.cursor = {x, y};
        });

        auto cursor_x = 0.0;
        auto cursor_y = 0.0;
        glfwGetCursorPos(&get(), &cursor_x, &cursor_y);
        input_.cursor = {cursor_x, cursor_y};

        [[maybe_unused]] static constinit auto flag = true;
        assert(flag);
        flag = false;
    }

    window(const window&) noexcept                    = delete;
    auto operator=(const window&) noexcept -> window& = delete;

    window(window&& other) noexcept
        : raw_{std::move(other.raw_)}, input_{other.input_}, extent_{other.extent_} {
        glfwSetWindowUserPointer(&get(), this);
    }

    auto operator=(window&&) && noexcept -> window& = delete;

    auto operator=(window&& other) & noexcept -> window& {
        if (this == &other) return *this;

        raw_    = std::move(other.raw_);
        input_  = other.input_;
        extent_ = other.extent_;

        glfwSetWindowUserPointer(&get(), this);
        return *this;
    }

    ~window() noexcept = default;

    void open() noexcept { glfwSetWindowShouldClose(&get(), GLFW_FALSE); }

    void close() noexcept { glfwSetWindowShouldClose(&get(), GLFW_TRUE); }

    void poll_events() noexcept {
        glfwPollEvents();
        input_.update();
    }

    [[nodiscard]] auto key_action(const key button) const noexcept -> action {
        return input_.keys.get_action(button);
    }

    [[nodiscard]] auto create_surface(hgn::instance& instance
    ) noexcept -> std::expected<hgn::surface_khr, hgn::result> {
        auto* raw = static_cast<hgn::raw::surface_khr*>(nullptr);
        return hgn::to_expected(glfwCreateWindowSurface(&instance.get(), &get(), nullptr, &raw))
            .transform([&]() noexcept -> hgn::surface_khr {
                return hgn::surface_khr{*raw, instance.get()};
            });
    }

    [[nodiscard]] auto is_open() noexcept -> bool { return glfwWindowShouldClose(&get()) == 0; }

    [[nodiscard]] auto width() const noexcept -> std::uint32_t { return extent_[0]; }

    [[nodiscard]] auto height() const noexcept -> std::uint32_t { return extent_[1]; }

    [[nodiscard]] auto cursor() const noexcept -> glm::vec2 { return input_.cursor; }

    [[nodiscard]] auto cursor_input_mode() noexcept -> enum cursor {
        return static_cast<enum cursor>(glfwGetInputMode(&get(), GLFW_CURSOR));
    };

    void cursor_input_mode(const enum cursor mode) noexcept {
        glfwSetInputMode(&get(), GLFW_CURSOR, static_cast<int>(mode));
    }

    [[nodiscard]] auto get() noexcept -> raw::window& { return *raw_; }

  private:
    std::unique_ptr<raw::window, decltype([](raw::window* ptr) noexcept -> void {
                        glfwDestroyWindow(ptr);
                        glfwTerminate();
                    })>
                               raw_;
    detail::input              input_;
    glm::vec<2, std::uint32_t> extent_;
};
}  // namespace kgm