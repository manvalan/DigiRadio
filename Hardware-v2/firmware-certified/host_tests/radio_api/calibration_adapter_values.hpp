// uses-cert: stamp-file GOLD 742D-64D5-560E-B28E
/// @file
/// Values of the tests of the calibration port.
#pragma once

#include <cstdint>

#include "api/calibration_views.hpp"
#include "core/quantity.hpp"
#include "radio/calibration_outcome.hpp"
#include "radio/crystal_types.hpp"

namespace radio_api_test {

/// A station inside the FM band and one outside it.
constexpr core::Frequency<core::kHz> kInBand{100000};
constexpr core::Frequency<core::kHz> kOutOfBand{120000};

/// A crystal the chip accepts.
constexpr core::Frequency<core::Hz> kAccepted{19199750};

/// Settings of a change.
constexpr std::uint8_t kBiasSetting = 80;
constexpr std::uint8_t kTrimSetting = 3;

/// The time the calls are given.
constexpr core::Delay<core::ms> kMeasureWithin{30000};
constexpr core::Delay<core::ms> kApplyWithin{10000};

/// The clock of the adapter and the two deadlines.
constexpr std::uint64_t kNow = 1000;
constexpr std::uint64_t kMeasureDeadline = 31000;
constexpr std::uint64_t kApplyDeadline = 11000;

/// A measured error.
constexpr core::Deviation<core::ppm> kMeasured{20};

/// The values the radio proposes.
constexpr radio::PowerUpParams kProposed{
    radio::CrystalBias::fixed(kBiasSetting),
    radio::CrystalFrequency::fixed(kAccepted),
    radio::CrystalTrim::fixed(kTrimSetting)};

/// A proposal of the radio.
constexpr radio::CrystalProposal kProposal{
    kProposed, kMeasured, radio::ProposalKind::Changes,
    radio::StationCount::Two, radio::RestoreOutcome::Restored};

/// A report of the radio.
constexpr radio::ApplyReport kReport{radio::kDefaultPowerUp,
                                     radio::PersistOutcome::NotPersisted,
                                     radio::RestoreOutcome::Failed};

}  // namespace radio_api_test
