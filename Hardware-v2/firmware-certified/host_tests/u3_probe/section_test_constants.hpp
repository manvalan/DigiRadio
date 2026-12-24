// uses-cert: stamp-file GOLD 9BF1-3803-929E-B63A
/// @file
/// A read of U3 as the board should give it. This file holds values only.
#pragma once

#include <cstdint>
#include <string_view>

#include "probe_record.hpp"

namespace u3probe_test {

/// A GD25Q128 that is idle, read by hand.
inline constexpr u3probe::ProbeResult kGoodRead{
    'a', 0, 0, {0xC8, 0x40, 0x18}, {1, true, false, false, 55}};

/// Its object in the member.
inline constexpr std::string_view kGoodReadJson =
    R"({"p":"a","id":"C84018","sr":"00","fn":1,"ie":1,)"
    R"("pu":0,"pd":0,"in":55})";

/// MCU_SEL has three bits.
inline constexpr std::uint8_t kWidestFunction = 7;

}  // namespace u3probe_test
