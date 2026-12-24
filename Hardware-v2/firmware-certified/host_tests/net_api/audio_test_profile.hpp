// uses-cert: stamp-file GOLD 6186-9AAD-E923-ABAD
/// @file
/// The factory profile of the legacy firmware, shared by the audio tests.
#pragma once

#include <array>

#include "api/audio_views.hpp"
#include "audio_test_constants.hpp"

namespace api_test {

/// The factory profile.
// uses-cert: stamp GOLD 5D79-1A0A-D530-3645
inline api::AudioProfileView factoryProfile()
{
    api::AudioProfileView profile;
    profile.eq = std::to_array(kFactoryBands);
    return profile;
}

}  // namespace api_test
