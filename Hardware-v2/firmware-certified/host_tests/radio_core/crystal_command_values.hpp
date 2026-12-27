// uses-cert: stamp-file GOLD 8C5F-4093-E3C1-4BEE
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

/// The values of the boot tests under a trial that sets all five.
constexpr radio::PowerUpParams kFullTrialParams{
    radio::CrystalBias::fixed(kTrialIbias),
    radio::CrystalFrequency::fixed(core::Frequency<core::Hz>(kXtalHz)),
    radio::CrystalTrim::fixed(kTrialCtun),
    kTrialCommandParams.extras};

}  // namespace radio_test
