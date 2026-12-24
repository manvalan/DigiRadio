// uses-cert: stamp-file GOLD ABBB-2C1F-87B3-0B82
/// @file
/// Sample views of the sound and DSP contract tests.
#pragma once

#include "api/level_meters.hpp"
#include "api_sound_test_constants.hpp"

namespace api_test {

/// The levels of the contract test.
// uses-cert: stamp GOLD 96FF-37BD-96F5-E52F
inline api::AudioLevelsView sampleLevels()
{
    return {{kLong, kLoud}, {kSilent, kHalf}, {kFullScale, kQuarterStep}};
}

/// The meters of the contract test.
// uses-cert: stamp GOLD D02C-3EEE-71B9-62A7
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
