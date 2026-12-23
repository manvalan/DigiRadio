// uses-cert: stamp-file GOLD 98AE-8B66-9204-A04A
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
// uses-cert: stamp GOLD B90D-2DBA-7D53-5D62
core::EqBand band()
{
    return {core::EqFrequency::make(values::kProfileHz).value(),
            core::QFactor::make(values::kProfileQ).value(),
            core::EqGain::make(values::kProfileGain).value()};
}

/// The factory profile with the band in this stage.
// uses-cert: stamp GOLD 4F32-29AA-B821-D80D
core::SoundProfile withBandAt(std::uint8_t stage)
{
    return core::SoundProfile::factory()
        .withStage(core::EqStageIndex::make(stage).value(), band())
        .value();
}

/// The command for a profile of the source.
// uses-cert: stamp GOLD A6E2-5829-0E6F-7F9C
dsp::ApplySourceSound commandFor(ProfiledSource source,
                                 const core::SoundProfile& profile)
{
    return dsp_ports::sourceSoundOf(source, profile).value();
}

/// The wanted band of the tests as the DSP holds it.
// uses-cert: stamp GOLD CC33-15D4-0785-5A82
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
// uses-cert: stamp GOLD 5C72-CEC4-070B-CF5F
TEST(SourceSoundMapping, RefusesABandInTheLockedStage)
{
    EXPECT_EQ(dsp_ports::checkLocked(band()).error(),
              svc::SinkError::Rejected);
    EXPECT_TRUE(dsp_ports::checkLocked(core::FactoryStage{}));
    EXPECT_FALSE(core::SoundProfile::factory().withStage(
        core::EqStageIndex::make(core::kLockedStage).value(), band()));
}

/// Each source trims the input it comes in by.
// uses-cert: stamp GOLD F7F1-3461-D851-265D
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
// uses-cert: stamp GOLD B177-DD98-1238-AEBC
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
// uses-cert: stamp GOLD A84A-4EB9-7389-F3A0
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
// uses-cert: stamp GOLD 417E-4A64-D4E3-34F0
TEST(SourceSoundMapping, CarriesLevelLoudnessAndBass)
{
    const auto profile =
        core::SoundProfile::factory()
            .withLevel(core::TrimGain::make(values::kSourceLevel).value())
            .withLoudness(core::LoudnessMode::Off)
            .withBass({core::BassEnhancerMode::Off,
                       core::BassIntensity::make(values::kSourceBass)
                           .value()});
    const auto command = commandFor(ProfiledSource::Dab, profile);
    EXPECT_EQ(command.trim.gain.decibels(), values::kSourceLevelDb);
    EXPECT_EQ(command.loudness.mode, dsp::LoudnessMode::Off);
    EXPECT_EQ(command.bass.mode, dsp::BassEnhancerMode::Off);
    EXPECT_EQ(command.bass.intensity.percent(), values::kSourceBassPercent);
}

/// The level is added to the calibration and stays in the trim's range.
// uses-cert: stamp GOLD 3508-25FD-7E3C-DEC3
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
// uses-cert: stamp GOLD F66D-C584-32E0-B702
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
