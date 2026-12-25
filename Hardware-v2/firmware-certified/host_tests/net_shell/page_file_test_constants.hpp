// uses-cert: stamp-file GOLD F2B7-BA4B-B04A-0C5B
/// @file
/// Numbers of the page file tests.
#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace net_shell_test {

/// A gzip page as far as the envelope is concerned.
constexpr std::array<std::uint8_t, 5> kPageBody{0x1f, 0x8b, 0x08, 0x00, 0x42};

/// A CRC whose hex digits are all different.
constexpr std::uint32_t kSampleCrc = 0x0a1b2c3d;

/// The tag text of kSampleCrc.
constexpr std::string_view kSampleCrcText{"0a1b2c3d"};

}  // namespace net_shell_test
