// uses-cert: stamp-file GOLD D7B9-C61D-FF7D-0509
/// @file
/// Host tests of the translation of a sound profile into the DSP command.

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <utility>

#include "core/sound_profile.hpp"
#include "dsp/eq_constants.hpp"
#include "dsp_ports/source_sound_mapping.hpp"
#include "dsp_ports_test_constants.hpp"

namespace {

namespace values = dsp_ports::test;
using svc::ProfiledSource;

/// The band of the tests.
// uses-cert: stamp GOLD 419E-8268-56F9-036F
core::EqBand band()
{
    return {core::EqFrequency::make(values::kProfileHz).value(),
            core::QFactor::make(values::kProfileQ).value(),
            core::EqGain::make(values::kProfileGain).value()};
}

/// The factory profile with the band in this stage.
// uses-cert: stamp GOLD 22F4-766C-45AC-83B5
core::SoundProfile withBandAt(std::uint8_t stage)
{
    return core::SoundProfile::factory()
        .withStage(core::EqStageIndex::make(stage).value(), band())
        .value();
}

/// The command for a profile of the source.
// uses-cert: stamp GOLD 2753-5942-B48A-6B73
dsp::ApplySourceSound commandFor(ProfiledSource source,
                                 const core::SoundProfile& profile)
{
    return dsp_ports::sourceSoundOf(source, profile).value();
}

/// The wanted band of the tests as the DSP holds it.
// uses-cert: stamp GOLD BE2E-DE0B-9B77-36DF
dsp::EqStageSetting wantedBand()
{
    return dsp::EqBandSetting::make(values::kProfileHzAsked,
                                    values::kProfileQAsked,
                                    values::kProfileGainDb)
        .value();
}

}  // namespace

/// A band in the locked stage is refused; the factory stage passes. A
/// profile cannot even be built with one.
// uses-cert: stamp GOLD BB37-01E9-7F5B-E04D
TEST(SourceSoundMapping, RefusesABandInTheLockedStage)
{
    EXPECT_EQ(dsp_ports::checkLocked(band()).error(),
              svc::SinkError::Rejected);
    EXPECT_TRUE(dsp_ports::checkLocked(core::FactoryStage{}));
    EXPECT_FALSE(core::SoundProfile::factory().withStage(
        core::EqStageIndex::make(core::kLockedStage).value(), band()));
}

/// Each source trims the input it comes in by.
// uses-cert: stamp GOLD 6E66-2DF8-D296-80B3
TEST(SourceSoundMapping, TrimsTheInputOfTheSource)
{
    const auto factory = core::SoundProfile::factory();
    for (const auto& [source, input] :
         {std::pair{ProfiledSource::Fm, dsp::TrimInput::Radio},
          std::pair{ProfiledSource::Dab, dsp::TrimInput::Radio},
          std::pair{ProfiledSource::Bluetooth, dsp::TrimInput::Bluetooth},
          std::pair{ProfiledSource::Esp32, dsp::TrimInput::Esp32}}) {
        EXPECT_EQ(commandFor(source, factory).trim.input, input);
    }
}

/// The factory profile asks for the program alone.
// uses-cert: stamp GOLD 764F-032F-BA4D-A363
TEST(SourceSoundMapping, TheFactoryProfileIsTheProgram)
{
    const auto command =
        commandFor(ProfiledSource::Fm, core::SoundProfile::factory());
    for (const auto& stage : command.eq.profile.stages) {
        EXPECT_FALSE(stage);
    }
    for (const auto& stage : command.eq.free.stages) {
        EXPECT_FALSE(stage);
    }
    EXPECT_EQ(command.trim.gain.decibels(), 0);
    EXPECT_EQ(command.loudness.mode, dsp::LoudnessMode::Off);
    EXPECT_EQ(command.bass.mode, dsp::BassEnhancerMode::On);
}

/// Bands of the profile and free bands go to their own stages.
// uses-cert: stamp GOLD 64B3-DAE2-413F-B91B
TEST(SourceSoundMapping, PutsEachBandInItsStage)
{
    const auto profile = commandFor(
        ProfiledSource::Fm, withBandAt(values::kProfileBandStage));
    EXPECT_EQ(profile.eq.profile.stages.at(
                  values::kProfileBandStage - dsp::kEqFirstProfileStage),
              wantedBand());
    const auto free = commandFor(
        ProfiledSource::Fm, withBandAt(values::kFreeBandStage));
    EXPECT_EQ(free.eq.free.stages.at(
                  values::kFreeBandStage - dsp::kEqFirstFreeStage),
              wantedBand());
}

/// Level, loudness and bass enhancer follow the profile.
// uses-cert: stamp GOLD 6E2D-B605-C7F8-0BCC
TEST(SourceSoundMapping, CarriesLevelLoudnessAndBass)
{
    const auto profile =
        core::SoundProfile::factory()
            .withLevel(core::TrimGain::make(values::kSourceLevel).value())
            .withLoudness(core::LoudnessMode::On)
            .withBass({core::BassEnhancerMode::Off,
                       core::BassIntensity::make(values::kSourceBass)
                           .value()});
    const auto command = commandFor(ProfiledSource::Dab, profile);
    EXPECT_EQ(command.trim.gain.decibels(), values::kSourceLevelDb);
    EXPECT_EQ(command.loudness.mode, dsp::LoudnessMode::On);
    EXPECT_EQ(command.bass.mode, dsp::BassEnhancerMode::Off);
    EXPECT_EQ(command.bass.intensity.percent(), values::kSourceBassPercent);
}

/// The level is added to the calibration and stays in the trim's range.
// uses-cert: stamp GOLD 90A8-EB1C-DCA6-2904
TEST(SourceSoundMapping, AddsTheCalibrationWithinTheRange)
{
    const auto top = dsp_ports::trimOf(
        core::TrimGain::make(values::kLevelUp).value(),
        values::kCalibrationUp);
    EXPECT_EQ(top->decibels(), values::kTrimTopDb);
    const auto bottom = dsp_ports::trimOf(
        core::TrimGain::make(values::kLevelBottom).value(),
        values::kCalibrationDown);
    EXPECT_EQ(bottom->decibels(), values::kTrimBottomDb);
}

/// Every cause of the DSP has its failure of the sink.
// uses-cert: stamp GOLD 95D2-37BC-FBC6-8DD7
TEST(SourceSoundMapping, MapsEveryCause)
{
    using dsp::DspError;
    using svc::SinkError;
    for (const auto& [cause, failure] :
         {std::pair{DspError::NotPowered, SinkError::AnalogOff},
          std::pair{DspError::CoreNotRunning, SinkError::NotReady},
          std::pair{DspError::Timeout, SinkError::Timeout},
          std::pair{DspError::OutcomeUnknown, SinkError::Timeout},
          std::pair{DspError::BadArgument, SinkError::Rejected},
          std::pair{DspError::Unstable, SinkError::Rejected},
          std::pair{DspError::ReadbackMismatch, SinkError::Failed},
          std::pair{DspError::Spi, SinkError::Failed},
          std::pair{DspError::Unhealthy, SinkError::Failed},
          std::pair{DspError::Busy, SinkError::Failed}}) {
        EXPECT_EQ(dsp_ports::sinkErrorOf(cause), failure);
    }
}
