// uses-cert: stamp-file GOLD C064-3D8D-4209-7DBE
/// @file
/// The stand-in of the saved audio profile.
#include <gtest/gtest.h>

#include "composition/no_stored_profile.hpp"

namespace {

// NOLINTNEXTLINE
// uses-cert: stamp GOLD 446A-8B1B-0DCE-5B5C
TEST(NoStoredProfile, HasNothingToApplyAgainSoARecallGoesOn)
{
    composition::NoStoredProfile profile;
    api::IStoredAudioProfile &port = profile;

    EXPECT_TRUE(port.reapply().has_value());
}

}  // namespace
