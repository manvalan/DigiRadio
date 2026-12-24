// uses-cert: stamp-file GOLD D6AC-D012-A630-8E86
/// @file
/// Values of the host tests of the peripheral checks, written by hand from
/// the sheet.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"

#include "diag/diag_checks.hpp"

namespace diag_test {

/// Age written for a pass that never expires.
inline constexpr std::uint32_t kNeverExpiresMs = 0;

/// The longest a pass of each check counts, in the order of the list.
inline constexpr std::array<std::uint32_t, diag::kPeripheralCheckCount>
    kSheetAgesMs = {10000,  10000, 180000, 180000, 0,      3000,
                    3000,   3000, 180000, 0,      10000};

/// Clock reading just after the wrap.
inline constexpr std::uint32_t kAfterWrapMs = 9;

/// Time from the last instant of the clock to kAfterWrapMs.
inline constexpr std::uint32_t kAcrossWrapAgeMs = 10;

/// Stability windows a check is left without running.
inline constexpr std::uint32_t kWindowsWaited = 3;

/// Rounds of a test where two tasks meet.
inline constexpr int kRaceRounds = 1000;

/// Errors of platform::PlatformError.
inline constexpr std::size_t kErrorCount = 8;

/// A fault byte of REG0C with BAT_FAULT only.
inline constexpr std::uint8_t kBatteryFaultOnly = 0x08;

/// A fault byte of REG0C with a code in NTC_FAULT only.
inline constexpr std::uint8_t kNtcFaultOnly = 0x02;

/// A fault byte of REG0C with every fault but those of the battery.
inline constexpr std::uint8_t kChargerFaultsOnly = 0xF0;

/// How long the Wi-Fi stays away in the middle of the trial hour.
inline constexpr core::Delay<core::ms> kWifiOutage{30000};

/// Ten minutes into the trial of an image, in ms.
inline constexpr std::uint64_t kTenMinutesMs = 600000;

/// One minute past the hour of the trial of an image, in ms.
inline constexpr std::uint64_t kSixtyOneMinutesMs = 3660000;

/// Age of the last power reading when one pass of the services loop is
/// held for its whole call bound (2 s) after a poll period (1 s), plus one
/// period of the loop (100 ms), in ms.
inline constexpr std::uint64_t kHeldLoopAgeMs = 3100;

/// The power checks, fed by the same poll of the services loop.
inline constexpr std::array kPowerChecks = {diag::PeripheralCheck::Charger,
                                            diag::PeripheralCheck::Gauge,
                                            diag::PeripheralCheck::Battery};

}  // namespace diag_test
