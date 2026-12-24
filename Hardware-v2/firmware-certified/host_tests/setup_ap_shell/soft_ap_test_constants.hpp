// uses-cert: stamp-file GOLD 96EA-D476-D1D7-AC6F
/// @file
/// Values of the tests of the soft access point.
#pragma once

#include <array>
#include <cstdint>

#include "core/id_constants.hpp"

namespace setup_ap_test {

/// A board address ending in CC 4D.
constexpr std::array<std::uint8_t, core::kMacAddressLength> kBoardAddress{
    0x10, 0x20, 0x30, 0x40, 0xCC, 0x4D};

/// A valid passphrase.
constexpr char kPassphrase[] = "abcdefgh";

}  // namespace setup_ap_test
