// uses-cert: stamp-file GOLD 779D-11AA-207D-55C1
/// @file
/// The factory profile of the legacy firmware, shared by the audio tests.
#pragma once

#include <array>

#include "api/audio_views.hpp"
#include "audio_test_constants.hpp"

namespace api_test {

/// The factory profile.
// uses-cert: stamp GOLD 3813-9DE5-DB6E-95BD
inline api::AudioProfileView factoryProfile()
{
    api::AudioProfileView profile;
    profile.eq = std::to_array(kFactoryBands);
    return profile;
}

}  // namespace api_test
