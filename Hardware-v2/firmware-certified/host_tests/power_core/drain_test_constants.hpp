// uses-cert: stamp-file GOLD 21B4-377F-AFA3-0D40
/// @file
/// Runs of the history and the figures they give, for the tests of the
/// estimates.
#pragma once

#include <cstdint>

#include "electrical_test_constants.hpp"
#include "power/charger_measurements.hpp"

namespace power_test {

/// Consecutive minutes with the SOC falling by the same steps each.
// uses-cert: stamp GOLD 5D59-C7E4-BF2F-10C9
struct Run {
    /// First minute.
    std::uint32_t first;
    /// How many minutes.
    std::uint32_t minutes;
    /// SOC of the first one, 1/256 %.
    std::uint16_t soc;
    /// Fall each minute.
    std::uint16_t stepsPerMinute;
    /// VBUS during the run.
    power::VbusPresence vbus;
};

/// Minutes 2 to 32 on battery: 30 minutes falling 640 steps (2.5 %) in all.
constexpr Run kHalfHour{2, 31, 12800, 640 / 30, power::VbusPresence::Absent};

/// The fall of kHalfHour is 30 x 21 = 630 steps.
constexpr std::int32_t kWindowCurrentMa = 148;

/// One step of error over 30 minutes, rounded up.
constexpr std::int32_t kWindowErrorMa = 1;

/// 148 mA at 3.8 V.
constexpr std::int32_t kWindowPowerMw = 562;

/// Seconds of kHalfHour.
constexpr std::int64_t kHalfHourSeconds = 1800;

/// 630 steps of 11100 mWh.
constexpr std::int32_t kEnergyMwh = 273;

/// CRATE of -48 steps on 3000 mAh.
constexpr std::int32_t kRateCurrentMa = 300;

/// Ten samples: nine minutes from the first to the last.
constexpr Run kTenMinutesShort{
    0, 10, 12800, 21, power::VbusPresence::Absent};

/// The eleventh sample, ten minutes after the first.
constexpr Run kEleventhMinute{
    10, 1, 12590, 0, power::VbusPresence::Absent};

/// A SOC that does not move.
constexpr Run kStill{0, 31, 12800, 0, power::VbusPresence::Absent};

/// Five minutes on battery after a hole in the history.
constexpr Run kAfterAGap{40, 5, 12000, 21, power::VbusPresence::Absent};

/// Five minutes on the input right after kHalfHour.
constexpr Run kPluggedAfter{33, 5, 12000, 0, power::VbusPresence::Present};

/// Two minutes on the input right before kHalfHour.
constexpr Run kPluggedBefore{0, 2, 12800, 0, power::VbusPresence::Present};

/// Ten minutes with the SOC still, the start of the runs of the edge of the
/// fall.
constexpr Run kStillTenMinutes{0, 10, 12800, 0, power::VbusPresence::Absent};

/// The eleventh minute four steps lower: the least fall that counts.
constexpr Run kFourStepsLower{10, 1, 12796, 0, power::VbusPresence::Absent};

/// The eleventh minute three steps lower: one step short.
constexpr Run kThreeStepsLower{10, 1, 12797, 0, power::VbusPresence::Absent};

/// The minute right after kHalfHour, whose VBUS was not read.
constexpr std::uint32_t kUnreadVbusMinute = 33;

/// Three minutes on battery right after that minute.
constexpr Run kAfterTheUnread{34, 3, 12000, 21, power::VbusPresence::Absent};

}  // namespace power_test
