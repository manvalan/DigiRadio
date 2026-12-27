// uses-cert: stamp-file GOLD 4555-4E80-502C-7F86
/// @file
/// Property 0x1712 as the datasheet gives it, written by hand and not
/// taken from the code under test.
#pragma once

#include <cstdint>

namespace radio_test {

/// FM_TUNE_FE_CFG and DAB_TUNE_FE_CFG (AN649): the front end switch.
constexpr std::uint16_t kFrontEndConfigId = 0x1712;

/// Bit 0 VHFSW: 0 switch open (the FM default), 1 switch closed (the DAB
/// default). The other bits stay 0.
constexpr std::uint16_t kSwitchOpen = 0x0000;
constexpr std::uint16_t kSwitchClosed = 0x0001;

}  // namespace radio_test
