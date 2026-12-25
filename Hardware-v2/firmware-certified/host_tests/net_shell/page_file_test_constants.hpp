// uses-cert: stamp-file GOLD 7EAA-CF1C-036A-48B0
/// @file
/// Numbers of the page file tests.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace net_shell_test {

/// A gzip page as far as the envelope is concerned.
constexpr std::array<std::uint8_t, 5> kPageBody{0x1f, 0x8b, 0x08, 0x00, 0x42};

/// A CRC whose hex digits are all different.
constexpr std::uint32_t kSampleCrc = 0x0a1b2c3d;

/// The tag text of kSampleCrc.
constexpr std::string_view kSampleCrcText{"0a1b2c3d"};

/// Bytes of a small staged page.
constexpr std::size_t kSmallPage = 64;

/// Bytes of a staged page in the thread test: large enough for a torn copy
/// to show.
constexpr std::size_t kLargePage = 32 * 1024;

/// Changes of the page source in its thread test.
constexpr std::size_t kCellChanges = 20000;

/// Pages the loader stages in the thread test.
constexpr std::size_t kStagedPages = 40;

}  // namespace net_shell_test
