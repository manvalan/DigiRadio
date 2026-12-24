// uses-cert: stamp-file GOLD E217-FB80-3DA2-D2A1
/// @file
/// Settings of the buses the adapters drive. This file holds values only,
/// so that every number has one name.
#pragma once

#include <cstddef>
#include <cstdint>

namespace platform_shell {

/// Clock of the I2C bus, in hertz, for every device on it.
constexpr std::uint32_t kI2cSclHz = 100000;
/// Glitches on the I2C lines shorter than this many clock cycles of the
/// controller are filtered out (the value ESP-IDF calls typical).
constexpr std::uint8_t kI2cGlitchIgnoreCount = 7;
/// Bits in one byte; SPI transactions count their length in bits.
constexpr std::size_t kBitsPerByte = 8;

}  // namespace platform_shell
