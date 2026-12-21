// uses-cert: stamp-file GOLD 85A3-2F38-95C9-52E8
/// @file
/// Constants used only by the host tests of the boot core.
#pragma once

#include <cstddef>
#include <cstdint>

namespace boot_test {

/// Two-minute window of the earlier firmware. The product raises any window
/// below the approved minimum, so tests use it to prove that the raise holds.
constexpr std::uint32_t kLegacyStabilityWindowMs = 120000;

/// Bytes of the sample firmware body sent in an OTA upload.
constexpr std::size_t kSampleBodyBytes = 8;

/// Size of one block of the sample firmware body.
constexpr std::size_t kSampleBlockBytes = 3;

/// Bytes of a body that is shorter than its declared length.
constexpr std::size_t kShortBodyBytes = 5;

/// Bytes of a body that is longer than its declared length.
constexpr std::size_t kLongBodyBytes = 9;

/// Bytes the body reader serves before a read failure.
constexpr std::size_t kBodyFailsAfterBytes = 3;

/// Consecutive health reads checked by the health endpoint test.
constexpr std::size_t kRepeatedHealthReads = 1000;

/// Uptime of the sample board in the health and confirmation tests.
constexpr std::uint32_t kSampleUptimeMs = 700000;

/// Length of the safe image on the sample board.
constexpr std::size_t kSafeSlotSample = 1;

/// Rounds of beats and queries the cross-thread heartbeat tests run.
constexpr std::uint32_t kConcurrentRounds = 20000;

/// Confirm periods the cycle runs before the window, in the recheck test.
constexpr std::size_t kRecheckedPeriods = 3;

/// Delay the Architect set before a board with no way in leaves for safe.
constexpr std::uint32_t kExpectedNoCredentialsDelayMs = 120000;

/// Tasks the Architect wants the heartbeat table to hold.
constexpr std::size_t kExpectedSupervisedTasks = 10;

}  // namespace boot_test
