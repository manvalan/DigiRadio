// uses-cert: stamp-file GOLD D51A-9BF7-C03F-0527
/// @file
/// Host tests of the translation between app profile and DSP values.

#include <gtest/gtest.h>

#include "dsp_ports/factory_sound.hpp"
#include "dsp_ports/profile_mapping.hpp"
#include "dsp_ports_test_constants.hpp"

namespace {

using api::AudioSource;
using api::PortFailure;
using dsp::DspError;
using dsp::SourceIndex;

/// Settings of a chip on this input at the asked volume.
// uses-cert: stamp GOLD 75B1-2263-B530-6DD0
dsp::AudioSettings on(SourceIndex input)
{
    return {dsp_ports::test::kAskedDb, false, input};
}

/// The profile seen for this input with the sound of the program.
// uses-cert: stamp GOLD E63A-BCBA-9652-13FB
std::expected<api::AudioProfileView, PortFailure> seenOn(SourceIndex input)
{
    dsp_ports::FactorySound factory;
    return dsp_ports::profileOf(on(input), *factory.current());
}

}  // namespace

/// Volume on both channels, source by name, the sound given.
// uses-cert: stamp GOLD 2CEA-1A99-73FD-F1BC
TEST(ProfileMapping, ShowsTheSettingsOfTheChip)
{
    dsp_ports::SoundView sound;
    sound.eq.back().gainDb = dsp_ports::test::kOtherGainDb;
    sound.enhancements.bassLevel = dsp_ports::test::kSomeLevel;
    const auto seen =
        dsp_ports::profileOf(on(SourceIndex::Radio), sound);
    ASSERT_TRUE(seen);
    EXPECT_EQ(seen->source, AudioSource::Radio);
    EXPECT_EQ(seen->master.leftDb, dsp_ports::test::kAskedDb);
    EXPECT_EQ(seen->master.rightDb, dsp_ports::test::kAskedDb);
    EXPECT_EQ(seen->eq.back().gainDb, dsp_ports::test::kOtherGainDb);
    EXPECT_EQ(seen->enhancements.bassLevel, dsp_ports::test::kSomeLevel);
}

/// The three inputs with a name, both ways; the ESP32 input has none.
// uses-cert: stamp GOLD 85BA-B17A-472B-C93D
TEST(ProfileMapping, NamesTheInputs)
{
    EXPECT_EQ(seenOn(SourceIndex::Bluetooth)->source,
              AudioSource::Bluetooth);
    EXPECT_EQ(seenOn(SourceIndex::Beep)->source, AudioSource::Beep);
    EXPECT_EQ(seenOn(SourceIndex::Esp32).error(), PortFailure::Unavailable);
    EXPECT_EQ(dsp_ports::inputOf(AudioSource::Radio), SourceIndex::Radio);
    EXPECT_EQ(dsp_ports::inputOf(AudioSource::Bluetooth),
              SourceIndex::Bluetooth);
    EXPECT_EQ(dsp_ports::inputOf(AudioSource::Beep), SourceIndex::Beep);
    EXPECT_EQ(dsp_ports::inputOf(AudioSource::Esp32), SourceIndex::Esp32);
}

/// Unequal or too loud channels cannot be applied.
// uses-cert: stamp GOLD CBCF-27AF-83BC-0C22
TEST(ProfileMapping, RefusesVolumesTheChipCannotDo)
{
    using namespace dsp_ports::test;
    EXPECT_TRUE(dsp_ports::canApply({kAskedDb, kAskedDb}));
    EXPECT_TRUE(dsp_ports::canApply({kTopDb, kTopDb}));
    EXPECT_TRUE(dsp_ports::canApply({kShownSilenceDb, kShownSilenceDb}));
    EXPECT_FALSE(dsp_ports::canApply({kAskedDb, kOtherDb}));
    EXPECT_FALSE(dsp_ports::canApply({kTooLoudDb, kTooLoudDb}));
}

/// Every cause of a failed command has its answer for the app.
// uses-cert: stamp GOLD B8B8-1515-6428-D3DB
TEST(ProfileMapping, MapsTheFailures)
{
    using dsp_ports::portFailureOf;
    EXPECT_EQ(portFailureOf(DspError::NotPowered), PortFailure::AnalogOff);
    EXPECT_EQ(portFailureOf(DspError::Timeout), PortFailure::Timeout);
    EXPECT_EQ(portFailureOf(DspError::OutcomeUnknown), PortFailure::Timeout);
    EXPECT_EQ(portFailureOf(DspError::Busy), PortFailure::Unavailable);
    EXPECT_EQ(portFailureOf(DspError::BadArgument), PortFailure::Rejected);
    EXPECT_EQ(portFailureOf(DspError::Unhealthy), PortFailure::Rejected);
    EXPECT_EQ(portFailureOf(DspError::Spi), PortFailure::Rejected);
}

/// A silent chip is shown as -96 dB, which the app draws as zero.
// uses-cert: stamp GOLD FD5C-7153-1FFD-2836
TEST(ProfileMapping, ShowsSilenceAsTheBottomOfTheRange)
{
    using namespace dsp_ports::test;
    const auto seen = dsp_ports::profileOf(
        {kChipSilenceDb, false, SourceIndex::Radio}, {});
    ASSERT_TRUE(seen);
    EXPECT_EQ(seen->master.leftDb, kShownSilenceDb);
    EXPECT_EQ(seen->master.rightDb, kShownSilenceDb);
}
