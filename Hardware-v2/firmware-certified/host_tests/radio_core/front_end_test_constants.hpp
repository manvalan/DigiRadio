// uses-cert: stamp-file GOLD CDC3-BEE4-AFD2-9E31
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

/// TUNE_FE_VARM and TUNE_FE_VARB of both bands (AN649): the varactor line.
constexpr std::uint16_t kFrontEndSlopeId = 0x1710;
constexpr std::uint16_t kFrontEndInterceptId = 0x1711;

/// The rows of AN851 Fig. 18 the firmware sends today, before any curve:
/// FM VARM -4683 and VARB 483, DAB VARM -1879 and VARB 454.
constexpr std::uint16_t kFmSlopeToday = 0xEDB5;
constexpr std::uint16_t kFmInterceptToday = 0x01E3;
constexpr std::uint16_t kDabSlopeToday = 0xF8A9;
constexpr std::uint16_t kDabInterceptToday = 0x01C6;

}  // namespace radio_test
