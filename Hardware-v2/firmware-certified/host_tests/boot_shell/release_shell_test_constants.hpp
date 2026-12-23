// uses-cert: stamp-file GOLD 9081-564C-034E-D224
/// @file
/// Numbers of the tests of the release adapters.
#pragma once

#include <array>
#include <cstdint>

#include "core/ids.hpp"

namespace boot_shell_test {

/// The bytes of 192.168.1.20.
constexpr std::array<std::uint8_t, core::Ipv4Tag::kLength> kAddressBytes{
    192, 168, 1, 20};

}  // namespace boot_shell_test
