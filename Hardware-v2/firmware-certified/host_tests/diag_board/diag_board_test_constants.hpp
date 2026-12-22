// uses-cert: stamp-file GOLD 32F9-8E00-6AC2-ED53
/// @file
/// Values of the host tests of the checks of the board.
#pragma once

#include <cstdint>

#include "core/quantity.hpp"

namespace diag_test {

/// Uptime of a first reading.
inline constexpr core::Delay<core::ms> kFirstReadAt{5000};
/// The same uptime as a reading keeps it.
inline constexpr std::uint32_t kFirstReadMs = 5000;
/// Uptime of a later reading.
inline constexpr std::uint32_t kLaterReadMs = 6000;

/// A fault byte of REG0C with BAT_FAULT and an input charge fault.
inline constexpr std::uint8_t kBatteryAndInputFault = 0x18;
/// A fault byte of REG0C with the watchdog and boost faults.
inline constexpr std::uint8_t kWatchdogAndBoostFault = 0xC0;


/// Last uptime at which the gauge is still warming, then the first after.
inline constexpr std::uint32_t kStillWarmingMs = 999;
/// First uptime at which the charge of the gauge is valid.
inline constexpr std::uint32_t kWarmedUpMs = 1000;
/// A cell voltage of a charged battery.
inline constexpr core::Voltage<core::mV> kCellVoltage{3900};
/// The voltage a VCELL register of 0xFFFF reads as.
inline constexpr core::Voltage<core::mV> kBlankCellVoltage{5119};
/// The highest voltage below the full scale.
inline constexpr core::Voltage<core::mV> kBelowFullScale{5118};
/// A SOC register of a charged battery.
inline constexpr std::uint16_t kChargeRegister = 0x5000;
/// A SOC register that reads blank.
inline constexpr std::uint16_t kBlankRegister = 0xFFFF;

}  // namespace diag_test
