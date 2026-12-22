// uses-cert: stamp-file GOLD 691B-5838-96E1-AED0
/// @file
/// Constants used only by the host tests of the boot core.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"

namespace boot_test {

/// Two-minute window of the earlier firmware. The product raises any window
/// below the approved minimum, so tests use it to prove that the raise holds.
constexpr core::Delay<core::ms> kLegacyStabilityWindow{120000};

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
constexpr core::Delay<core::ms> kSampleUptime{700000};

/// Length of the safe image on the sample board.
constexpr std::size_t kSafeSlotSample = 1;

/// Rounds of beats and queries the cross-thread heartbeat tests run.
constexpr std::uint32_t kConcurrentRounds = 20000;

/// Confirm periods the cycle runs before the window, in the recheck test.
constexpr std::size_t kRecheckedPeriods = 3;

/// Delay the Architect set before a board with no way in leaves for safe.
constexpr core::Delay<core::ms> kExpectedNoCredentialsDelay{120000};

/// Seconds of the confirm window, one second short of it, and the instant at
/// which the analog domain goes off in the restart test.
constexpr core::Delay<core::s> kOneHour{3600};
constexpr core::Delay<core::ms> kOneHourMs{3600000};
constexpr core::Delay<core::ms> kJustUnderOneHourMs{3599000};
constexpr core::Delay<core::ms> kAnalogDropMs{3000000};
constexpr core::Delay<core::ms> kAnalogBackMs{3001000};

/// Instant at which a count restarted at kAnalogBackMs completes its hour.
constexpr core::Delay<core::ms> kRestartedHourMs{6601000};

/// Time the safe image has to be placed on the flash.
constexpr core::Delay<core::ms> kTenMinutesMs{600000};

/// Hours a board without consent or with a failed check is left running.
constexpr std::int64_t kManyHours = 5;

}  // namespace boot_test
