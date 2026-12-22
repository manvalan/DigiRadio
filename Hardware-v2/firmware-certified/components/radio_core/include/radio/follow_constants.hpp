// uses-cert: stamp-file GOLD C315-0F25-D467-8FAB
/// @file
/// Numbers of service following.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"
#include "radio/signal_types.hpp"

namespace radio {

/// Weak measures in a row that start a search.
constexpr std::size_t kWeakObservations = 3;

/// The thresholds of FM following: a weak station, the least an
/// alternative must have, and how much better it must be.
// uses-cert: stamp GOLD 18EE-8A7C-6945-F0D8
struct FmFollowLimits {
    SignalStrength weak;
    SignalStrength minimum;
    core::Level<core::dB> gain;
    core::Delay<core::ms> settle;
    core::Delay<core::ms> cooldown;
    core::Delay<core::ms> piWait;
};

/// 12 dBuV, 5 dBuV, 6 dB, 8 s of listening, 20 s between searches and
/// 200 ms to hear the PI of a candidate.
constexpr FmFollowLimits kFmFollowLimits{
    {12}, {5}, core::Level<core::dB>{6}, core::Delay<core::ms>{8000},
    core::Delay<core::ms>{20000}, core::Delay<core::ms>{200}};

/// Pause between two reads of the RDS of a candidate.
constexpr core::Delay<core::ms> kAfPiPoll{20};

/// Time between two turns while a search runs.
constexpr core::Delay<core::ms> kFollowStepPeriod{100};

/// Time between two turns otherwise.
constexpr core::Delay<core::ms> kFollowIdlePeriod{1000};

/// DAB is weak below this FIC quality, good enough to return above the
/// second.
constexpr core::Ratio<core::percent> kDabWeakFic{25};
constexpr core::Ratio<core::percent> kDabReturnFic{60};

/// Listening before a search and between two searches on DAB.
constexpr core::Delay<core::ms> kDabSettle{8000};
constexpr core::Delay<core::ms> kDabCooldown{30000};

/// Linking older than this is read again.
constexpr core::Delay<core::ms> kDabLinkageMaxAge{60000};

/// Looks at a DAB tune and at a service list before giving up, one per
/// turn of kFollowStepPeriod.
constexpr std::size_t kDabTuneLooks = 40;
constexpr std::size_t kDabListLooks = 50;

/// Minutes between the tries to return to DAB: default and largest; zero
/// is never.
constexpr std::uint16_t kDabReturnDefaultMinutes = 10;
constexpr std::uint16_t kDabReturnMaxMinutes = 120;

/// A minute.
constexpr core::Delay<core::ms> kMinute{60000};

}  // namespace radio
