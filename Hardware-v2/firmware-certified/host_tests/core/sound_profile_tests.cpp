// uses-cert: stamp-file GOLD 775F-C1E1-4AA6-66E0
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
// uses-cert: stamp GOLD D530-D441-5A87-D81B
core::EqStageIndex stageNumber(std::uint8_t number)
{
    return core::EqStageIndex::make(number).value();
}

/// A valid band that cuts.
// uses-cert: stamp GOLD 0103-A76D-6839-8DDD
core::EqBand cutBand()
{
    return {core::EqFrequency::make(kMiddleHz).value(),
            core::QFactor::make(kFineQ).value(),
            core::EqGain::make(kCutGain).value()};
}

/// Parts of the factory profile.
// uses-cert: stamp GOLD 7965-C617-11C1-C88A
core::SoundProfileParts factoryParts()
{
    const auto factory = core::SoundProfile::factory();
    return {{}, factory.level(), factory.loudness(), factory.bass()};
}

// uses-cert: stamp GOLD 0CF6-1BF5-E016-776F
TEST(EqRanges, FrequencyStopsAtTheAudibleBand)
{
    EXPECT_FALSE(core::EqFrequency::make(kBelowLowestHz).has_value());
    EXPECT_TRUE(core::EqFrequency::make(kLowestHz).has_value());
    EXPECT_TRUE(core::EqFrequency::make(kHighestHz).has_value());
    EXPECT_FALSE(core::EqFrequency::make(kAboveHighestHz).has_value());
}

// uses-cert: stamp GOLD AF2A-2CCA-BF29-8DFB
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

// uses-cert: stamp GOLD 24C7-D2AA-601B-C654
TEST(EqRanges, QualityRefusesWhatIsNotANumber)
{
    EXPECT_FALSE(core::QFactor::make(kNotANumber).has_value());
    EXPECT_FALSE(core::QFactor::make(kInfinite).has_value());
    EXPECT_FALSE(core::QFactor::make(-kInfinite).has_value());
}

// uses-cert: stamp GOLD 4C48-4C69-2A3F-03E4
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

// uses-cert: stamp GOLD 350B-9F5A-AE69-3B1D
TEST(EqRanges, ThereAreTenStages)
{
    EXPECT_TRUE(core::EqStageIndex::make(kLastStageNumber).has_value());
    EXPECT_FALSE(core::EqStageIndex::make(kNoStageNumber).has_value());
}

// uses-cert: stamp GOLD 7A48-6E44-ED17-A8DC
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

// uses-cert: stamp GOLD 6369-5440-8DB3-50A6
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

// uses-cert: stamp GOLD 7848-999C-825D-9863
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

// uses-cert: stamp GOLD CAB0-2B4C-0258-035C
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
                         .withLoudness(core::LoudnessMode::Off)
                         .withBass(off);

    EXPECT_EQ(all.stage(stageNumber(kFreeStageNumber)),
              core::EqStage{cutBand()});
    EXPECT_EQ(all.level(), trim);
    EXPECT_EQ(all.loudness(), core::LoudnessMode::Off);
    EXPECT_EQ(all.bass(), off);
    EXPECT_NE(all, factory);
}

}  // namespace
