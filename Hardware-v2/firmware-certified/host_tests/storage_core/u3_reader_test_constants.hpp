// uses-cert: stamp-file GOLD 91D4-1FE4-AE4C-2ADD
/// @file
/// Answers of U3 in the tests of the read by hand. This file holds values
/// only.
#pragma once

#include <cstdint>

#include "storage/jedec_id.hpp"

namespace storage_test {

/// Status register 1 of an idle part.
inline constexpr std::uint8_t kIdleStatus = 0x00;
/// Status register 1 while a write runs.
inline constexpr std::uint8_t kBusyStatus = 0x01;
/// What a line that nothing drives reads with its pull-down.
inline constexpr std::uint8_t kSilentLow = 0x00;
/// What a line held high reads.
inline constexpr std::uint8_t kSilentHigh = 0xFF;
/// The GD25Q128 of the boards.
inline constexpr storage::JedecId kBoardU3{0xC8, 0x40, 0x18};
/// The flash of U7, a known part in the wrong place.
inline constexpr storage::JedecId kBoardU7{0xEF, 0x60, 0x15};
/// Write Enable, which a read must never send.
inline constexpr std::uint8_t kWriteEnableValue = 0x06;

}  // namespace storage_test
