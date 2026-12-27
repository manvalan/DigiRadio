// uses-cert: stamp-file GOLD 287D-B48F-0E4F-354B
/// @file
/// The typed crystal values behind the expected POWER_UP bytes.
#pragma once

#include "radio/crystal_types.hpp"
#include "radio_test_constants.hpp"

namespace radio_test {

/// The crystal values of the POWER_UP byte test.
constexpr radio::PowerUpParams kCommandParams{
    radio::CrystalBias::fixed(kIbias),
    radio::CrystalFrequency::fixed(core::Frequency<core::Hz>(kXtalHz)),
    radio::CrystalTrim::fixed(kCtun)};

/// The same crystal values with the trial extras.
constexpr radio::PowerUpParams kTrialCommandParams{
    radio::CrystalBias::fixed(kIbias),
    radio::CrystalFrequency::fixed(core::Frequency<core::Hz>(kXtalHz)),
    radio::CrystalTrim::fixed(kCtun),
    radio::PowerUpExtras{radio::CrystalRunBias::fixed(kTrialRunBias),
                         radio::TrSize::fixed(kTrialTrSize),
                         radio::PowerUpArg9::fixed(kTrialArg9)}};

}  // namespace radio_test
