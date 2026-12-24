// uses-cert: stamp-file GOLD 97F6-ED3A-255E-4FD0
/// @file
/// Tests of the types of a sound profile.
#include <gtest/gtest.h>

#include <cstddef>
#include <variant>

#include "core/sound_profile.hpp"
#include "profile_test_constants.hpp"

namespace {

using namespace core_test;

/// The stage of that number.
// uses-cert: stamp GOLD 19C2-CB81-A42B-5FE6
core::EqStageIndex stageNumber(std::uint8_t number)
{
    return core::EqStageIndex::make(number).value();
}

/// A valid band that cuts.
// uses-cert: stamp GOLD 7A9A-A3C4-63B4-F7C7
core::EqBand cutBand()
{
    return {core::EqFrequency::make(kMiddleHz).value(),
            core::QFactor::make(kFineQ).value(),
            core::EqGain::make(kCutGain).value()};
}

/// Parts of the factory profile.
// uses-cert: stamp GOLD 5C88-E1E6-13E7-930D
core::SoundProfileParts factoryParts()
{
    const auto factory = core::SoundProfile::factory();
    return {{}, factory.level(), factory.loudness(), factory.bass()};
}

// uses-cert: stamp GOLD 8BD6-D223-5206-46E2
TEST(EqRanges, FrequencyStopsAtTheAudibleBand)
{
    EXPECT_FALSE(core::EqFrequency::make(kBelowLowestHz).has_value());
    EXPECT_TRUE(core::EqFrequency::make(kLowestHz).has_value());
    EXPECT_TRUE(core::EqFrequency::make(kHighestHz).has_value());
    EXPECT_FALSE(core::EqFrequency::make(kAboveHighestHz).has_value());
}

// uses-cert: stamp GOLD 4105-8E7E-729A-5FAB
TEST(EqRanges, QualityIsKeptInHundredthsInsideItsRange)
{
    EXPECT_FALSE(core::QFactor::make(kBelowLowestQ).has_value());
    EXPECT_TRUE(core::QFactor::make(kLowestQ).has_value());
    EXPECT_TRUE(core::QFactor::make(kHighestQ).has_value());
    EXPECT_FALSE(core::QFactor::make(kAboveHighestQ).has_value());
    EXPECT_EQ(core::QFactor::make(kFineQ).value().value(), kFineQHundredths);
    EXPECT_EQ(core::QFactor::make(kFineQHundredths),
              core::QFactor::make(kFineQ));
}

// uses-cert: stamp GOLD 9C12-6E29-CE73-55D1
TEST(EqRanges, QualityRefusesWhatIsNotANumber)
{
    EXPECT_FALSE(core::QFactor::make(kNotANumber).has_value());
    EXPECT_FALSE(core::QFactor::make(kInfinite).has_value());
    EXPECT_FALSE(core::QFactor::make(-kInfinite).has_value());
}

// uses-cert: stamp GOLD 4A53-5960-2754-30D5
TEST(EqRanges, GainLevelAndIntensityStopAtTheirEnds)
{
    EXPECT_TRUE(core::EqGain::make(kTopGain).has_value());
    EXPECT_TRUE(core::EqGain::make(kBottomGain).has_value());
    EXPECT_FALSE(core::EqGain::make(kTooHighGain).has_value());
    EXPECT_FALSE(core::EqGain::make(kTooLowGain).has_value());
    EXPECT_TRUE(core::TrimGain::make(kTopTrim).has_value());
    EXPECT_TRUE(core::TrimGain::make(kBottomTrim).has_value());
    EXPECT_FALSE(core::TrimGain::make(kTooHighTrim).has_value());
    EXPECT_FALSE(core::TrimGain::make(kTooLowTrim).has_value());
    EXPECT_TRUE(core::BassIntensity::make(kTopBass).has_value());
    EXPECT_FALSE(core::BassIntensity::make(kTooMuchBass).has_value());
}

// uses-cert: stamp GOLD 9F3A-0DBB-EDDF-8A8C
TEST(EqRanges, ThereAreTenStages)
{
    EXPECT_TRUE(core::EqStageIndex::make(kLastStageNumber).has_value());
    EXPECT_FALSE(core::EqStageIndex::make(kNoStageNumber).has_value());
}

// uses-cert: stamp GOLD 9D45-4B38-2208-3C80
TEST(SoundProfileValue, TheFactoryProfileLeavesTheProgramAsItIs)
{
    const auto factory = core::SoundProfile::factory();

    for (std::uint8_t n = 0; n <= kLastStageNumber; ++n) {
        EXPECT_TRUE(std::holds_alternative<core::FactoryStage>(
            factory.stage(stageNumber(n))));
    }
    EXPECT_EQ(factory.level().value(), kNoGain);
    EXPECT_EQ(factory.loudness(), core::LoudnessMode::Off);
    EXPECT_EQ(factory.bass().mode, core::BassEnhancerMode::On);
    EXPECT_EQ(factory.bass().intensity.value(), kFullBass);
}

// uses-cert: stamp GOLD 5545-C028-8EF2-C76B
TEST(SoundProfileValue, TheFirstStageCannotBeChanged)
{
    auto parts = factoryParts();
    parts.bands[kLockedStageNumber] = cutBand();

    EXPECT_EQ(core::SoundProfile::make(parts),
              std::unexpected(core::ProfileError::LockedStage));
    EXPECT_EQ(core::SoundProfile::factory().withStage(
                  stageNumber(kLockedStageNumber), cutBand()),
              std::unexpected(core::ProfileError::LockedStage));
    EXPECT_TRUE(core::SoundProfile::factory()
                    .withStage(stageNumber(kLockedStageNumber),
                               core::FactoryStage{})
                    .has_value());
}

// uses-cert: stamp GOLD DDB3-C7D0-BC14-B3D3
TEST(SoundProfileValue, ABandWithoutGainIsTheFactoryStage)
{
    auto flat = cutBand();
    flat.gain = core::EqGain::make(kNoGain).value();
    auto parts = factoryParts();
    parts.bands[kFreeStageNumber] = flat;
    const auto made = core::SoundProfile::make(parts);
    const auto changed = core::SoundProfile::factory().withStage(
        stageNumber(kFreeStageNumber), flat);

    EXPECT_EQ(made, core::SoundProfile::factory());
    EXPECT_EQ(changed, core::SoundProfile::factory());
}

// uses-cert: stamp GOLD 0C28-79EF-78B8-A53C
TEST(SoundProfileValue, EachWitherChangesOnlyItsField)
{
    const auto factory = core::SoundProfile::factory();
    const auto trim = core::TrimGain::make(kSoftTrim).value();
    const core::BassEnhancer off{core::BassEnhancerMode::Off,
                                 factory.bass().intensity};
    const auto banded = factory.withStage(stageNumber(kFreeStageNumber),
                                          cutBand());
    const auto all = banded.value()
                         .withLevel(trim)
                         .withLoudness(core::LoudnessMode::On)
                         .withBass(off);

    EXPECT_EQ(all.stage(stageNumber(kFreeStageNumber)),
              core::EqStage{cutBand()});
    EXPECT_EQ(all.level(), trim);
    EXPECT_EQ(all.loudness(), core::LoudnessMode::On);
    EXPECT_EQ(all.bass(), off);
    EXPECT_NE(all, factory);
}

}  // namespace
