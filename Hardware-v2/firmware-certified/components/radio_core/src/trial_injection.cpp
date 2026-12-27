// uses-cert: stamp-file GOLD 7F2A-7762-AA88-573C
/// @file
/// The injection of the trial image.

#include "radio/trial_injection.hpp"

namespace radio {

// uses-cert: stamp GOLD F029-2B3F-C37C-FF67
void TrialInjection::choose(TuneInjection injection) noexcept
{
    chosen_.store(injection);
}

// uses-cert: stamp GOLD 4997-5513-97EE-FFF7
TuneInjection TrialInjection::injection() const noexcept
{
    return chosen_.load();
}

}  // namespace radio
