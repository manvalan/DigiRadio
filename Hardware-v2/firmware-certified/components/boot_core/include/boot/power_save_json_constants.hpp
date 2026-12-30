// uses-cert: stamp-file GOLD DD11-89E5-312B-F47F
/// @file
/// Names of the health card for the sleep of the Wi-Fi station.
#pragma once

namespace boot {

/// Name of the member with the sleep the driver holds for the station.
constexpr char kJsonPowerSaveField[] = "ps";

/// The station never sleeps.
constexpr char kJsonPowerSaveNone[] = "none";

/// Modem sleep woken at every DTIM.
constexpr char kJsonPowerSaveMinModem[] = "min_modem";

/// Modem sleep woken at the listen interval.
constexpr char kJsonPowerSaveMaxModem[] = "max_modem";

}  // namespace boot
