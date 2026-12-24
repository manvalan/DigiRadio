// uses-cert: stamp-file GOLD 0712-57B2-7F22-2204
/// @file
/// Tests of the level of the fade out.
#include <gtest/gtest.h>

#include "sleep_test_constants.hpp"
#include "svc/sleep_fade.hpp"

namespace {

using namespace svc_test;
using svc::fadedVolume;

// uses-cert: stamp GOLD 5C46-0734-4A08-FFF4
TEST(SleepFade, GoesFromTheChosenVolumeDownToSilence)
{
    EXPECT_EQ(fadedVolume(kQuietChoice, kNoProgress), kQuietChoice);
    EXPECT_EQ(fadedVolume(kQuietChoice, kHalfProgress), kQuietAtHalf);
    EXPECT_EQ(fadedVolume(kQuietChoice, kLastProgress), kQuietAtLast);
    EXPECT_EQ(fadedVolume(kQuietChoice, kFullProgress), kSilent);
}

// uses-cert: stamp GOLD 9581-FCB9-A0DB-0954
TEST(SleepFade, ReachesSilenceFromAnyChosenVolume)
{
    EXPECT_EQ(fadedVolume(kFlatChoice, kHalfProgress), kFlatAtHalf);
    EXPECT_EQ(fadedVolume(kFlatChoice, kFullProgress), kSilent);
    EXPECT_EQ(fadedVolume(kSilent, kHalfProgress), kSilent);
    EXPECT_EQ(fadedVolume(kLoudestChoice, kHalfProgress), kLoudestAtHalf);
}

}  // namespace
