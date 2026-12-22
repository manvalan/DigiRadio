// uses-cert: stamp-file GOLD 93E7-DE99-79E4-87A2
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
// uses-cert: stamp GOLD 591F-C891-372F-D782
dsp::AudioSettings on(SourceIndex input)
{
    return {dsp_ports::test::kAskedDb, false, input};
}

/// The profile seen for this input with the sound of the program.
// uses-cert: stamp GOLD A736-F43A-655C-6F93
std::expected<api::AudioProfileView, PortFailure> seenOn(SourceIndex input)
{
    dsp_ports::FactorySound factory;
    return dsp_ports::profileOf(on(input), *factory.current());
}

}  // namespace

/// Volume on both channels, source by name, the sound given.
// uses-cert: stamp GOLD C942-FFF0-936A-B753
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
// uses-cert: stamp GOLD 937D-56D9-9671-213F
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
// uses-cert: stamp GOLD BDA8-9143-C7BA-F675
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
// uses-cert: stamp GOLD 7C98-2AD5-4898-83BA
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
// uses-cert: stamp GOLD EF16-ADA2-83D7-D36A
TEST(ProfileMapping, ShowsSilenceAsTheBottomOfTheRange)
{
    using namespace dsp_ports::test;
    const auto seen = dsp_ports::profileOf(
        {kChipSilenceDb, false, SourceIndex::Radio}, {});
    ASSERT_TRUE(seen);
    EXPECT_EQ(seen->master.leftDb, kShownSilenceDb);
    EXPECT_EQ(seen->master.rightDb, kShownSilenceDb);
}
