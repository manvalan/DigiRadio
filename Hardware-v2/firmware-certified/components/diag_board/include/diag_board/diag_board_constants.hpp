// uses-cert: stamp-file GOLD B2B2-2E00-B433-CD62
/// @file
/// Words of the checks of the board. This file holds values only.
#pragma once

#include <array>

namespace diag {

/// Detail of a failed bootSafe(), indexed by platform::PlatformError.
inline constexpr std::array kBootSafeDetails = {
    "bootsafe_timeout",         "bootsafe_nack",
    "bootsafe_busy",            "bootsafe_bad_argument",
    "bootsafe_not_powered",     "bootsafe_driver",
    "bootsafe_ota_in_progress", "bootsafe_wrong_device",
    "bootsafe_write_protected", "bootsafe_denied"};

/// Detail of a charger that did not acknowledge.
inline constexpr char kNackDetail[] = "nack";
/// Detail of a charger that did not answer in time.
inline constexpr char kTimeoutDetail[] = "timeout";
/// Detail of another part answering at the charger's address.
inline constexpr char kWrongDeviceDetail[] = "wrong_device";
/// Detail of any other failed reading of the charger.
inline constexpr char kBusErrorDetail[] = "bus_error";
/// Detail of a present BAT_FAULT.
inline constexpr char kBatteryFaultDetail[] = "battery_fault";
/// Detail of a present NTC_FAULT.
inline constexpr char kNtcFaultDetail[] = "ntc_fault";

}  // namespace diag
