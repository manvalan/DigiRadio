// uses-cert: stamp-file GOLD 20E2-30F9-FECC-F443
/// @file
/// The stand-in of the saved audio profile.
#include <gtest/gtest.h>

#include "composition/no_stored_profile.hpp"

namespace {

// NOLINTNEXTLINE
// uses-cert: stamp GOLD 6F62-99EA-69B3-DF3C
TEST(NoStoredProfile, HasNothingToApplyAgainSoARecallGoesOn)
{
    composition::NoStoredProfile profile;
    api::IStoredAudioProfile &port = profile;

    EXPECT_TRUE(port.reapply().has_value());
}

}  // namespace
