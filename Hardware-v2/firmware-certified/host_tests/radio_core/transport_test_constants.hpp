// uses-cert: stamp-file GOLD CAC7-2EDE-6302-0AAA
/// @file
/// Values that the tests of the radio transport use. Expected values come
/// from the datasheet and the task, not from the code under test.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace radio_test {

/// Bytes of one CTS poll: the lead-in and STATUS0 to STATUS3.
constexpr std::size_t kPollLength = 5;

/// What a CTS poll clocks out: only zeros.
constexpr std::array<std::uint8_t, kPollLength> kPollBytes = {};

}  // namespace radio_test
