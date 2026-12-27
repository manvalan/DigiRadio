// uses-cert: stamp-file GOLD 054D-23A5-F075-1A71
/// @file
/// Host tests of the wrap of the trial image: the boot reads the trial
/// over the factory source and asks it to fall back.

#include <gtest/gtest.h>

#include "crystal_values.hpp"
#include "radio/trial_boot.hpp"
#include "radio_test_constants.hpp"

namespace {

/// A trial of TR_SIZE only.
// uses-cert: stamp GOLD E783-D8FA-BDE3-2F30
radio::PowerUpTrial trSizeOnly()
{
    radio::PowerUpTrial trial;
    trial.trSize = radio::TrSize::fixed(radio_test::kTrialTrSize);
    return trial;
}

}  // namespace

// uses-cert: stamp GOLD A46D-231D-A46E-4EF6
TEST(TrialBoot, HasNoTrialBeforeTheRadioWrapsTheFactory)
{
    radio::TrialBoot boot;
    EXPECT_EQ(boot.trial(), nullptr);
}

// uses-cert: stamp GOLD DE73-0199-D5E0-C08D
TEST(TrialBoot, TheBootReadsTheTrialAndAsksItToFallBack)
{
    radio_test::FixedPowerUp factory;
    radio::TrialBoot boot;
    const radio::BootSource source = boot.wrap(factory);
    ASSERT_NE(boot.trial(), nullptr);
    EXPECT_EQ(&source.source, boot.trial());
    EXPECT_EQ(source.fallback, boot.trial());
}

// uses-cert: stamp GOLD 264E-E23C-B10F-C029
TEST(TrialBoot, TheNextBootGetsTheAdoptedValues)
{
    radio_test::FixedPowerUp factory;
    radio::TrialBoot boot;
    const radio::BootSource source = boot.wrap(factory);
    boot.trial()->adopt(trSizeOnly());
    EXPECT_EQ(source.source.powerUp(), trSizeOnly().over(factory.powerUp()));
}
