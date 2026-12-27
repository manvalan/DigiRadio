// uses-cert: stamp-file GOLD 1074-E0E9-5115-7B04
/// @file
/// Host tests of the translation between app profile and DSP values.

#include <gtest/gtest.h>

#include "dsp_ports/dsp_ports_constants.hpp"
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

/// The profile seen with this chosen source and the sound of the program.
// uses-cert: stamp GOLD DC62-5E4E-4462-5A9F
api::AudioProfileView seenWith(svc::AudioSource chosen)
{
    dsp_ports::FactorySound factory;
    return dsp_ports::profileOf(on(SourceIndex::Radio), chosen,
                                *factory.current());
}

}  // namespace

/// Volume on both channels, source by name, the sound given.
// uses-cert: stamp GOLD 2FFB-F445-CDE4-0FC3
TEST(ProfileMapping, ShowsTheSettingsOfTheChip)
{
    dsp_ports::SoundView sound;
    sound.eq.back().gainDb = dsp_ports::test::kOtherGainDb;
    sound.enhancements.bassLevel = dsp_ports::test::kSomeLevel;
    const auto seen = dsp_ports::profileOf(
        on(SourceIndex::Radio), svc::AudioSource::Fm, sound);
    EXPECT_EQ(seen.source, AudioSource::Radio);
    EXPECT_EQ(seen.master.leftDb, dsp_ports::test::kAskedDb);
    EXPECT_EQ(seen.master.rightDb, dsp_ports::test::kAskedDb);
    EXPECT_EQ(seen.eq.back().gainDb, dsp_ports::test::kOtherGainDb);
    EXPECT_EQ(seen.enhancements.bassLevel, dsp_ports::test::kSomeLevel);
}

/// Every chosen source has its name, and every name its input.
// uses-cert: stamp GOLD CF87-F25D-C338-C500
TEST(ProfileMapping, NamesTheInputs)
{
    for (const auto& [chosen, shown] :
         {std::pair{svc::AudioSource::Fm, AudioSource::Radio},
          std::pair{svc::AudioSource::Dab, AudioSource::Radio},
          std::pair{svc::AudioSource::Bluetooth, AudioSource::Bluetooth},
          std::pair{svc::AudioSource::Esp32, AudioSource::Esp32},
          std::pair{svc::AudioSource::Beep, AudioSource::Beep}}) {
        EXPECT_EQ(seenWith(chosen).source, shown);
    }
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
// uses-cert: stamp GOLD 70E6-E687-16DF-EB73
TEST(ProfileMapping, ShowsSilenceAsTheBottomOfTheRange)
{
    using namespace dsp_ports::test;
    const auto seen = dsp_ports::profileOf(
        {kChipSilenceDb, false, SourceIndex::Radio}, svc::AudioSource::Fm,
        {});
    EXPECT_EQ(seen.master.leftDb, kShownSilenceDb);
    EXPECT_EQ(seen.master.rightDb, kShownSilenceDb);
}

/// Only a request that keeps the source has a second wait for its bands:
/// neither its own selector command nor one that follows it.
// uses-cert: stamp GOLD E08E-0141-3086-6528
TEST(ProfileMapping, ConfirmsLateBandsOnlyWithTheSourceKept)
{
    const auto patience = [](SourceIndex to, api::AudioSource after) {
        return dsp_ports::confirmPatienceFor({SourceIndex::Radio, to},
                                             {after});
    };
    EXPECT_EQ(patience(SourceIndex::Radio, api::AudioSource::Radio),
              dsp_ports::kProfileSameSourceConfirmTimeout);
    EXPECT_EQ(patience(SourceIndex::Bluetooth, api::AudioSource::Bluetooth),
              dsp_ports::kNoConfirmTimeout);
    EXPECT_EQ(patience(SourceIndex::Radio, api::AudioSource::Bluetooth),
              dsp_ports::kNoConfirmTimeout);
}
