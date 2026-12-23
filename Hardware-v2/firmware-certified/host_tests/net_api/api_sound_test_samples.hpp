// uses-cert: stamp-file GOLD C25A-F226-EECD-8726
/// @file
/// Sample views of the sound and DSP contract tests.
#pragma once

#include "api/level_meters.hpp"
#include "api_sound_test_constants.hpp"

namespace api_test {

/// The levels of the contract test.
// uses-cert: stamp GOLD 45D2-2646-8711-8CBA
inline api::AudioLevelsView sampleLevels()
{
    return {{kLong, kLoud}, {kSilent, kHalf}, {kFullScale, kQuarterStep}};
}

/// The meters of the contract test.
// uses-cert: stamp GOLD BA04-FEE6-97BA-5988
inline api::DspVuView sampleVu()
{
    return {{kLong, kLoud},
            {kSilent, kHalf},
            {kFullScale, kQuarterStep},
            {kLong, kLoud},
            {kSilent, kHalf},
            {kFullScale, kQuarterStep, kLong, kLoud, kSilent}};
}

}  // namespace api_test
