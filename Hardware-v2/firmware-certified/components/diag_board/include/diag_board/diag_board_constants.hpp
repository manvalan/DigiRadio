// uses-cert: stamp-file GOLD E5B7-3E4A-A169-AEC2
/// @file
/// Words of the checks of the board. This file holds values only.
#pragma once

#include <array>
#include <cstdint>

#include "core/quantity.hpp"

namespace diag {

/// Detail of a failed bootSafe(), indexed by platform::PlatformError.
inline constexpr std::array kBootSafeDetails = {
    "bootsafe_timeout",         "bootsafe_nack",
    "bootsafe_busy",            "bootsafe_bad_argument",
    "bootsafe_not_powered",     "bootsafe_driver",
    "bootsafe_ota_in_progress", "bootsafe_wrong_device",
    "bootsafe_write_protected", "bootsafe_denied"};

/// Detail of a failed safe charge configuration, indexed by
/// platform::PlatformError.
inline constexpr std::array kSafeConfigDetails = {
    "safe_config_timeout",         "safe_config_nack",
    "safe_config_busy",            "safe_config_bad_argument",
    "safe_config_not_powered",     "safe_config_driver",
    "safe_config_ota_in_progress", "safe_config_wrong_device",
    "safe_config_write_protected", "safe_config_denied"};

/// Detail of a chip whose bus was not opened.
inline constexpr char kBusUnavailableDetail[] = "bus_unavailable";
/// Words before the byte of a present fault of the charger.
inline constexpr char kChargerFaultWords[] = "fault_0x";

/// Digits of the bytes in a detail.
inline constexpr char kUpperHexDigits[] = "0123456789ABCDEF";
/// Bits of one hexadecimal digit.
inline constexpr unsigned kBitsPerHexDigit = 4;
/// Mask of the low hexadecimal digit of a byte.
inline constexpr unsigned kLowHexDigitMask = 0x0F;

/// Detail of a charger that did not acknowledge.
inline constexpr char kNackDetail[] = "nack";
/// Detail of a charger that did not answer in time.
inline constexpr char kTimeoutDetail[] = "timeout";
/// Detail of any other failed reading of the charger.
inline constexpr char kBusErrorDetail[] = "bus_error";
/// Detail of a present BAT_FAULT.
inline constexpr char kBatteryFaultDetail[] = "battery_fault";
/// Detail of a present NTC_FAULT.
inline constexpr char kNtcFaultDetail[] = "ntc_fault";


/// Time from the start before the charge of the gauge is valid
/// (MAX17048 p. 10).
inline constexpr core::Delay<core::ms> kGaugeWarmUp{1000};
/// The voltage a VCELL register of 0xFFFF reads as; no cell reaches it.
inline constexpr core::Voltage<core::mV> kGaugeFullScale{5119};
/// A register of the gauge that nothing drove.
inline constexpr std::uint16_t kBlankGaugeRegister = 0xFFFF;

/// Detail of a gauge that does not acknowledge.
inline constexpr char kGaugeAbsentDetail[] = "absent";
/// Detail of a device that answers but is not a MAX17048.
inline constexpr char kNotAGaugeDetail[] = "not_a_gauge";
/// Detail of figures that no cell gives.
inline constexpr char kImplausibleDetail[] = "implausible";
/// Detail of a reading taken before the gauge is ready.
inline constexpr char kWarmingDetail[] = "warming";

}  // namespace diag
