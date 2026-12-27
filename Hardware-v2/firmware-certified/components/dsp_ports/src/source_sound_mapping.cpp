// uses-cert: stamp-file GOLD A7A4-070B-E8AB-290A
/// @file
/// Translation of a sound profile into the command of the DSP task.

#include "dsp_ports/source_sound_mapping.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <variant>

#include "dsp/eq_constants.hpp"
#include "dsp_ports/dsp_ports_constants.hpp"
#include "dsp_ports/held_errors.hpp"

namespace dsp_ports {

static_assert(core::kEqStageCount == dsp::v6::kEqStageCount
                  && core::kLockedStage == dsp::kEqLockedStage,
              "a profile and the program have the same equalizer");

namespace {

/// The level in the dB of the DSP values.
// uses-cert: stamp GOLD A82B-7C31-2453-35A6
double decibelsOf(core::Level<core::ddB> level)
{
    return static_cast<double>(level.value()) * core::ddB::Scale::num
        / core::ddB::Scale::den;
}

/// Every cause here is a value the DSP cannot hold.
// uses-cert: stamp GOLD 143C-90B8-7444-D06B
svc::SinkError refused(dsp::DspError /*cause*/)
{
    return svc::SinkError::Rejected;
}

/// The input the source comes in by.
// uses-cert: stamp GOLD 2A8F-2098-C58B-76A5
dsp::TrimInput trimInputOf(svc::ProfiledSource source)
{
    switch (source) {
    case svc::ProfiledSource::Bluetooth:
        return dsp::TrimInput::Bluetooth;
    case svc::ProfiledSource::Esp32:
        return dsp::TrimInput::Esp32;
    case svc::ProfiledSource::Fm:
    case svc::ProfiledSource::Dab:
        break;
    }
    return dsp::TrimInput::Radio;
}

/// The setting of one stage; none for the factory stage.
// uses-cert: stamp GOLD 9BE3-037A-0A94-09FA
std::expected<dsp::EqStageSetting, svc::SinkError> settingOf(
    const core::EqStage& stage)
{
    const auto* band = std::get_if<core::EqBand>(&stage);
    if (band == nullptr) {
        return dsp::EqStageSetting{};
    }
    return dsp::EqBandSetting::make(
               band->frequency.value().value(),
               band->quality.value().value() / core::kQStepsPerUnit,
               decibelsOf(band->gain.value()))
        .transform([](const dsp::EqBandSetting& made) {
            return dsp::EqStageSetting{made};
        })
        .transform_error(refused);
}

/// The stage of the profile with this number.
// uses-cert: stamp GOLD E6D9-6788-35B1-414F
core::EqStage stageOf(const core::SoundProfile& profile, std::size_t number)
{
    // Callers count within the block, so the number is always a stage.
    return profile.stage(*core::EqStageIndex::make(
        static_cast<std::uint8_t>(number)));
}

/// Fills the settings from the stages of the profile starting at `first`.
template <std::size_t N>
// uses-cert: stamp GOLD C3FC-3B13-C426-F6DF
std::expected<void, svc::SinkError> fill(
    std::array<dsp::EqStageSetting, N>& settings,
    const core::SoundProfile& profile, std::size_t first)
{
    for (dsp::EqStageSetting& setting : settings) {
        const auto made = settingOf(stageOf(profile, first++));
        if (!made) {
            return std::unexpected(made.error());
        }
        setting = *made;
    }
    return {};
}

/// Every band of the profile but the locked one.
// uses-cert: stamp GOLD E206-59EB-E1B6-C5DF
std::expected<dsp::EqBands, svc::SinkError> bandsOf(
    const core::SoundProfile& profile)
{
    dsp::EqBands bands;
    return checkLocked(stageOf(profile, core::kLockedStage))
        .and_then([&] {
            return fill(bands.profile.stages, profile,
                        dsp::kEqFirstProfileStage);
        })
        .and_then([&] {
            return fill(bands.free.stages, profile, dsp::kEqFirstFreeStage);
        })
        .transform([&bands] { return bands; });
}

/// A failure of the DSP that is not a held sound, as the sink names it.
// uses-cert: stamp GOLD 1A41-FA92-F1B0-396F
svc::SinkError failureOfSink(dsp::DspError cause)
{
    if (cause == dsp::DspError::NotPowered) {
        return svc::SinkError::AnalogOff;
    }
    if (cause == dsp::DspError::CoreNotRunning) {
        return svc::SinkError::NotReady;
    }
    if (cause == dsp::DspError::Timeout
        || cause == dsp::DspError::OutcomeUnknown) {
        return svc::SinkError::Timeout;
    }
    if (cause == dsp::DspError::BadArgument
        || cause == dsp::DspError::Unstable) {
        return svc::SinkError::Rejected;
    }
    return svc::SinkError::Failed;
}

}  // namespace

// uses-cert: stamp GOLD 76D5-9419-1CD9-17FA
std::expected<void, svc::SinkError> checkLocked(const core::EqStage& stage)
{
    if (std::holds_alternative<core::EqBand>(stage)) {
        return std::unexpected(svc::SinkError::Rejected);
    }
    return {};
}

// uses-cert: stamp GOLD 4AB0-D737-615A-B85D
std::expected<dsp::TrimGain, svc::SinkError> trimOf(
    core::TrimGain level, core::Level<core::ddB> calibration)
{
    const core::Level<core::ddB> wanted = std::clamp(
        level.value() + calibration,
        core::Level<core::ddB>{core::TrimGainRange::kMin},
        core::Level<core::ddB>{core::TrimGainRange::kMax});
    return dsp::TrimGain::make(decibelsOf(wanted)).transform_error(refused);
}

// uses-cert: stamp GOLD 267F-FC6C-9116-E8F0
std::expected<dsp::ApplySourceSound, svc::SinkError> sourceSoundOf(
    svc::ProfiledSource source, const core::SoundProfile& profile)
{
    const dsp::TrimInput input = trimInputOf(source);
    const auto bands = bandsOf(profile);
    const auto trim = trimOf(
        profile.level(),
        kInputCalibration[static_cast<std::size_t>(input)]);
    if (!bands || !trim) {
        return std::unexpected(svc::SinkError::Rejected);
    }
    const auto loudness = profile.loudness() == core::LoudnessMode::On
        ? dsp::LoudnessMode::On
        : dsp::LoudnessMode::Off;
    return dsp::ApplySourceSound{*bands, {input, *trim}, {loudness}};
}

// uses-cert: stamp GOLD 8033-847C-C40E-2624
svc::SinkError sinkErrorOf(dsp::DspError cause)
{
    return heldSinkErrorOf(cause).value_or(failureOfSink(cause));
}

}  // namespace dsp_ports
