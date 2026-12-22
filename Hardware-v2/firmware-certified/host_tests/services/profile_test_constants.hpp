// uses-cert: stamp-file GOLD 986A-DB8E-1764-E342
/// @file
/// Values used by the tests of the sound profiles of the services.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"

namespace svc_test {

/// The band the tests put in the DAB profile.
constexpr core::Frequency<core::Hz> kBandHz{1000};
constexpr double kBandQ = 1.41;
constexpr core::Level<core::ddB> kBandGain{-35};

/// A stage that may be changed.
constexpr std::uint8_t kChangedStage = 3;

/// The level of the DAB profile.
constexpr core::Level<core::ddB> kDabLevel{-60};

/// Size of the stored profiles.
constexpr std::size_t kStoredProfilesBytes = 305;

/// Offsets inside the stored profiles: the version, the first record, its
/// stage 1 (kind and frequency), its loudness, its enhancer mode, the
/// quality of its stage 0.
constexpr std::size_t kVersionAt = 0;
constexpr std::size_t kStageZeroKindAt = 1;
constexpr std::size_t kStageOneKindAt = 8;
constexpr std::size_t kStageOneFrequencyAt = 9;
constexpr std::size_t kFirstLevelAt = 71;
constexpr std::size_t kFirstLoudnessAt = 73;
constexpr std::size_t kFirstBassModeAt = 74;
constexpr std::size_t kFirstBassIntensityAt = 75;

/// Bytes of the CRC-32 that closes the stored profiles.
constexpr std::size_t kCrcBytes = 4;

/// Values no encoder writes.
constexpr std::uint8_t kUnknownVersion = 2;
constexpr std::uint8_t kUnknownKind = 2;
constexpr std::uint8_t kBandKind = 1;
constexpr std::uint8_t kUnknownMode = 2;
constexpr std::uint8_t kTooMuchIntensity = 201;
constexpr std::uint8_t kTooHighLevelByte = 121;
constexpr std::uint8_t kJunk = 7;

}  // namespace svc_test

namespace svc_test {

/// Instants around the write delay, counted from the change at zero.
constexpr core::Delay<core::ms> kStart{0};
constexpr core::Delay<core::ms> kJustBeforeWrite{9999};
constexpr core::Delay<core::ms> kWriteDue{10000};
constexpr core::Delay<core::ms> kMidway{4000};
constexpr core::Delay<core::ms> kRetryDue{20000};

/// Instants around the reload delay.
constexpr core::Delay<core::ms> kFirstReload{1000};
constexpr core::Delay<core::ms> kTooSoonToReload{1999};
constexpr core::Delay<core::ms> kSecondReload{2000};

/// An instant past what 32 bits of milliseconds hold.
constexpr core::Delay<core::ms> kPast32Bits{5000000000};

/// Rounds of each thread in the concurrency tests.
constexpr int kConcurrentRounds = 1000;

}  // namespace svc_test

namespace svc_test {

/// The level a patch asks for.
constexpr core::Level<core::ddB> kPatchLevel{-30};

}  // namespace svc_test

namespace svc_test {

/// Share of the part "profiles" in the health section "services", quoted name
/// and colon included (composizione-servizi, 10.9-N14).
constexpr std::size_t kProfilesShareBytes = 80;

/// Quotes around the name and the colon after it.
constexpr std::size_t kMemberPunctuationBytes = 3;

}  // namespace svc_test
