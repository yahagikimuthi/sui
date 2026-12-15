#pragma once

#include <cstdint>

#include <glm/glm.hpp>

namespace use {
inline constexpr auto white   = glm::vec<4, std::uint8_t>{255, 255, 255, 255};
inline constexpr auto silver  = glm::vec<4, std::uint8_t>{192, 192, 192, 255};
inline constexpr auto gray    = glm::vec<4, std::uint8_t>{128, 128, 128, 255};
inline constexpr auto black   = glm::vec<4, std::uint8_t>{0, 0, 0, 255};
inline constexpr auto red     = glm::vec<4, std::uint8_t>{255, 0, 0, 255};
inline constexpr auto maroon  = glm::vec<4, std::uint8_t>{128, 0, 0, 255};
inline constexpr auto yellow  = glm::vec<4, std::uint8_t>{255, 255, 0, 255};
inline constexpr auto olive   = glm::vec<4, std::uint8_t>{128, 128, 0, 255};
inline constexpr auto lime    = glm::vec<4, std::uint8_t>{0, 255, 0, 255};
inline constexpr auto green   = glm::vec<4, std::uint8_t>{0, 128, 0, 255};
inline constexpr auto aqua    = glm::vec<4, std::uint8_t>{0, 255, 255, 255};
inline constexpr auto teal    = glm::vec<4, std::uint8_t>{0, 128, 128, 255};
inline constexpr auto blue    = glm::vec<4, std::uint8_t>{0, 0, 255, 255};
inline constexpr auto navy    = glm::vec<4, std::uint8_t>{0, 0, 128, 255};
inline constexpr auto fuchsia = glm::vec<4, std::uint8_t>{255, 0, 255, 255};
inline constexpr auto purple  = glm::vec<4, std::uint8_t>{128, 0, 128, 255};
}  // namespace use