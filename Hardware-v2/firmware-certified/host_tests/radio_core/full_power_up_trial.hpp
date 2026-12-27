// uses-cert: stamp-file GOLD 6FAB-F8EB-FCD9-8CE1
/// @file
/// A POWER_UP trial that sets all five of its values, each away from the
/// factory one.
#pragma once

#include "radio/power_up_trial.hpp"
#include "radio_test_constants.hpp"

namespace radio_test {

/// IBIAS, CTUN, IBIAS_RUN, TR_SIZE and ARG9 of a trial.
// uses-cert: stamp GOLD 975E-2661-DD15-23F8
inline radio::PowerUpTrial fullPowerUpTrial()
{
    radio::PowerUpTrial trial;
    trial.bias = radio::CrystalBias::fixed(kTrialIbias);
    trial.trim = radio::CrystalTrim::fixed(kTrialCtun);
    trial.runBias = radio::CrystalRunBias::fixed(kTrialRunBias);
    trial.trSize = radio::TrSize::fixed(kTrialTrSize);
    trial.arg9 = radio::PowerUpArg9::fixed(kTrialArg9);
    return trial;
}

}  // namespace radio_test
