// uses-cert: stamp-file GOLD A99B-3C81-27DF-10CF
/// @file
/// Clocks at which esp_flash tries U3, and the layout of its ID. This file
/// holds values only.
#pragma once

#include <array>
#include <cstdint>

#include "core/quantity.hpp"

namespace storage_shell {

/// Fastest first; the values of the firmware that used this board.
inline constexpr std::array kU3Clocks{
    core::Frequency<core::Hz>{10000000}, core::Frequency<core::Hz>{5000000},
    core::Frequency<core::Hz>{1000000}};

/// Hertz in one megahertz, the unit of the IDF device configuration.
inline constexpr std::int32_t kHertzPerMegahertz = 1000000;

/// Bits above the manufacturer byte of the ID that esp_flash answers.
inline constexpr std::uint32_t kIdMakerShift = 16;
/// Bits above the type byte of the ID that esp_flash answers.
inline constexpr std::uint32_t kIdTypeShift = 8;

}  // namespace storage_shell
