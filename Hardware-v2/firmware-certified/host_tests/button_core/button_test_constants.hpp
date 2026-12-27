// uses-cert: stamp-file GOLD D951-10EC-590C-8E37
/// @file
/// Numbers of the host tests of the button. Values only.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace button_test {

/// Microseconds in a millisecond.
inline constexpr std::int64_t kUsPerMs = 1000;

/// A press recorded with contact bounce, in ms: down, up and down again.
inline constexpr auto kBouncyPressMs = std::to_array<std::int64_t>(
    {100, 103, 105, 109, 112});
/// Its release, bouncing too.
inline constexpr auto kBouncyReleaseMs = std::to_array<std::int64_t>(
    {312, 315, 319});
/// A round well after the recorded release.
inline constexpr std::int64_t kAfterBouncesMs = 400;

/// Start of a plain press.
inline constexpr std::int64_t kPressAtMs = 100;
/// A spike shorter than the stable time.
inline constexpr std::int64_t kSpikeMs = 20;
/// A press believed but shorter than a touch.
inline constexpr std::int64_t kTooShortMs = 45;
/// The shortest touch.
inline constexpr std::int64_t kShortestTapMs = 50;
/// An ordinary touch.
inline constexpr std::int64_t kTapMs = 200;
/// The longest touch.
inline constexpr std::int64_t kLongestTapMs = 999;
/// No touch any more.
inline constexpr std::int64_t kFirstIgnoredMs = 1000;
/// The longest press that is ignored.
inline constexpr std::int64_t kLastIgnoredMs = 2999;
/// The shortest long press.
inline constexpr std::int64_t kFirstLongMs = 3000;
/// The long press of before, 15 s: still a long press.
inline constexpr std::int64_t kOldLongMs = 15000;
/// Well after any release: the level is believed.
inline constexpr std::int64_t kSettleMs = 100;
/// Just before the release is believed.
inline constexpr std::int64_t kNotYetStableMs = 39;
/// The stable time.
inline constexpr std::int64_t kStableMs = 40;
/// The next round after a press inside one round of 100 ms.
inline constexpr std::int64_t kRoundMs = 100;
/// A second press, well after the first.
inline constexpr std::int64_t kSecondPressAtMs = 2000;

/// Edges of a burst of bounces, more than the ring holds.
inline constexpr std::size_t kBurstEdges = 40;
/// Microseconds between two of them: the burst lasts 30 ms.
inline constexpr std::int64_t kBurstStepUs = 750;
/// Edges written while another thread reads.
inline constexpr std::int64_t kRaceEdges = 20000;
/// Turns of the ring of the wrap test.
inline constexpr std::size_t kWrapTurns = 3;
/// Edges written at each turn of the wrap test.
inline constexpr std::size_t kWrapBatch = 11;

/// Period of the services loop, in ms.
inline constexpr std::int64_t kTickMs = 100;
/// A time well after the recovery window, in ms.
inline constexpr std::int64_t kRunningMs = 20000;
/// Rounds of the thread test.
inline constexpr std::int64_t kRaceRounds = 500;

/// A press held from power on, longer than the recovery asks, in ms.
inline constexpr std::int64_t kHeldFromPowerMs = 12000;
/// One just too short for the recovery, in ms.
inline constexpr std::int64_t kAlmostRecoveryMs = 9900;
/// A press that starts just before the recovery window closes, in ms.
inline constexpr std::int64_t kLateStartMs = 4900;
/// Its release just before it would complete the recovery hold, in ms.
inline constexpr std::int64_t kLateAlmostEndMs = 14800;
/// Its release once the recovery hold is complete, in ms.
inline constexpr std::int64_t kLateRecoveryEndMs = 15000;

}  // namespace button_test
