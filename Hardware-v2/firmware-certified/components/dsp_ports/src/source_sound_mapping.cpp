// uses-cert: stamp-file GOLD A0EB-248C-0801-A699
/// @file
/// Translation of a sound profile into the command of the DSP task.

#include "dsp_ports/source_sound_mapping.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <variant>

#include "dsp/eq_constants.hpp"
#include "dsp_ports/dsp_ports_constants.hpp"

namespace dsp_ports {

static_assert(core::kEqStageCount == dsp::kEqStageCount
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

/// The command of the bass enhancer of the profile.
// uses-cert: stamp GOLD B67E-3162-8E26-E960
std::expected<dsp::SetBassEnhancer, svc::SinkError> bassOf(
    const core::BassEnhancer& bass)
{
    const auto mode = bass.mode == core::BassEnhancerMode::On
        ? dsp::BassEnhancerMode::On
        : dsp::BassEnhancerMode::Off;
    return dsp::BassIntensity::make(bass.intensity.value().value())
        .transform([mode](dsp::BassIntensity intensity) {
            return dsp::SetBassEnhancer{mode, intensity};
        })
        .transform_error(refused);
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

// uses-cert: stamp GOLD CD18-761B-D86D-097A
std::expected<dsp::ApplySourceSound, svc::SinkError> sourceSoundOf(
    svc::ProfiledSource source, const core::SoundProfile& profile)
{
    const dsp::TrimInput input = trimInputOf(source);
    const auto bands = bandsOf(profile);
    const auto trim = trimOf(
        profile.level(),
        kInputCalibration[static_cast<std::size_t>(input)]);
    const auto bass = bassOf(profile.bass());
    if (!bands || !trim || !bass) {
        return std::unexpected(svc::SinkError::Rejected);
    }
    const auto loudness = profile.loudness() == core::LoudnessMode::On
        ? dsp::LoudnessMode::On
        : dsp::LoudnessMode::Off;
    return dsp::ApplySourceSound{
        *bands, {input, *trim}, {loudness}, *bass};
}

// uses-cert: stamp GOLD 857F-9CC9-467C-855C
svc::SinkError sinkErrorOf(dsp::DspError cause)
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

}  // namespace dsp_ports
