// uses-cert: stamp-file GOLD 48CB-A4BC-121B-B9B6
/// @file
/// How the board is wired to the Si4684, as the legacy firmware drove it.
#pragma once

#include <cstdint>

namespace radio_shell {

/// Clock of the SPI bus to the chip, in hertz.
constexpr std::uint32_t kRadioSpiClockHz = 10000000;

/// SPI mode of the chip.
constexpr std::uint8_t kRadioSpiMode = 0;

/// Chip selects that may wait in the driver queue.
constexpr int kRadioSpiQueueSize = 1;

/// Crystal of the board: bias current, frequency in hertz and trim, the
/// legacy defaults of a board that was not calibrated.
constexpr std::uint8_t kXtalIbias = 72;
constexpr std::uint32_t kXtalHz = 19200000;
constexpr std::uint8_t kXtalCtun = 0;

}  // namespace radio_shell
