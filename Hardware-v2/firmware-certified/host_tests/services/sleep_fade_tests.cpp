// uses-cert: stamp-file GOLD 7C54-9437-AD2B-F542
/// @file
/// Tests of the level of the fade out.
#include <gtest/gtest.h>

#include "sleep_test_constants.hpp"
#include "svc/sleep_fade.hpp"

namespace {

using namespace svc_test;
using svc::fadedVolume;

// uses-cert: stamp GOLD D478-3C37-251D-0304
TEST(SleepFade, GoesFromTheChosenVolumeDownToSilence)
{
    EXPECT_EQ(fadedVolume(kQuietChoice, kNoProgress), kQuietChoice);
    EXPECT_EQ(fadedVolume(kQuietChoice, kHalfProgress), kQuietAtHalf);
    EXPECT_EQ(fadedVolume(kQuietChoice, kLastProgress), kQuietAtLast);
    EXPECT_EQ(fadedVolume(kQuietChoice, kFullProgress), kSilent);
}

// uses-cert: stamp GOLD 413A-8986-C08B-1588
TEST(SleepFade, ReachesSilenceFromAnyChosenVolume)
{
    EXPECT_EQ(fadedVolume(kFlatChoice, kHalfProgress), kFlatAtHalf);
    EXPECT_EQ(fadedVolume(kFlatChoice, kFullProgress), kSilent);
    EXPECT_EQ(fadedVolume(kSilent, kHalfProgress), kSilent);
    EXPECT_EQ(fadedVolume(kLoudestChoice, kHalfProgress), kLoudestAtHalf);
}

}  // namespace
