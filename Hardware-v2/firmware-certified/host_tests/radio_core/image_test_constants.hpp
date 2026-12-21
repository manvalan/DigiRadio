// uses-cert: stamp-file GOLD D06B-E89C-55D2-FA60
/// @file
/// Synthetic data of the image store host tests. No byte comes from a real
/// Si4684 firmware image.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace radio_test {

/// The nine characters of the standard CRC-32 check and their CRC.
constexpr std::array<std::uint8_t, 9> kCheckInput = {
    '1', '2', '3', '4', '5', '6', '7', '8', '9'};
constexpr std::uint32_t kCheckCrc = 0xCBF43926;

/// Size of the first piece when the check input is fed in two pieces.
constexpr std::size_t kCheckSplit = 4;

}  // namespace radio_test
