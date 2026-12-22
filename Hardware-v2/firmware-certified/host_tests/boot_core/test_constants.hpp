// uses-cert: stamp-file GOLD 8315-BFCC-ED12-3989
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

/// A press that starts too late to complete inside the recovery window.
constexpr core::Delay<core::ms> kLatePress{2500};

/// Last sample of the recovery window, one poll before it closes.
constexpr core::Delay<core::ms> kLastSamplePress{4980};

/// Release of a late press, after the window has closed.
constexpr core::Delay<core::ms> kReleaseAfterWindow{5500};

/// Wait after which that release is confirmed by the debounce.
constexpr core::Delay<core::ms> kReleaseSeen{5520};

/// Longest the sampling of the button may last: window plus hold.
constexpr core::Delay<core::ms> kExpectedSamplingLimit{8000};

}  // namespace boot_test
