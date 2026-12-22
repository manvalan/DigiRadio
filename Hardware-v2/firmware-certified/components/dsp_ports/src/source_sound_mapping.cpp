// uses-cert: stamp-file GOLD E3A6-C4E7-BE0D-DF1A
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
// uses-cert: stamp GOLD 5FF0-2A36-AB9A-5455
double decibelsOf(core::Level<core::ddB> level)
{
    return static_cast<double>(level.value()) * core::ddB::Scale::num
        / core::ddB::Scale::den;
}

/// Every cause here is a value the DSP cannot hold.
// uses-cert: stamp GOLD 0B19-B494-AA22-8464
svc::SinkError refused(dsp::DspError /*cause*/)
{
    return svc::SinkError::Rejected;
}

/// The input the source comes in by.
// uses-cert: stamp GOLD 450E-1610-43B7-7877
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
// uses-cert: stamp GOLD E3FF-147A-B937-61CA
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
// uses-cert: stamp GOLD D11D-65F0-DEF8-4965
core::EqStage stageOf(const core::SoundProfile& profile, std::size_t number)
{
    // Callers count within the block, so the number is always a stage.
    return profile.stage(*core::EqStageIndex::make(
        static_cast<std::uint8_t>(number)));
}

/// Fills the settings from the stages of the profile starting at `first`.
template <std::size_t N>
// uses-cert: stamp GOLD 0F03-D92D-CEBB-11B1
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
// uses-cert: stamp GOLD B276-C263-F000-8216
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
// uses-cert: stamp GOLD 24EA-0353-D7C5-791A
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

// uses-cert: stamp GOLD 1453-857E-4528-98D1
std::expected<void, svc::SinkError> checkLocked(const core::EqStage& stage)
{
    if (std::holds_alternative<core::EqBand>(stage)) {
        return std::unexpected(svc::SinkError::Rejected);
    }
    return {};
}

// uses-cert: stamp GOLD 8DAC-46B0-1ECC-E575
std::expected<dsp::TrimGain, svc::SinkError> trimOf(
    core::TrimGain level, core::Level<core::ddB> calibration)
{
    const core::Level<core::ddB> wanted = std::clamp(
        level.value() + calibration,
        core::Level<core::ddB>{core::TrimGainRange::kMin},
        core::Level<core::ddB>{core::TrimGainRange::kMax});
    return dsp::TrimGain::make(decibelsOf(wanted)).transform_error(refused);
}

// uses-cert: stamp GOLD 268E-7470-378E-D16F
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

// uses-cert: stamp GOLD 3887-6139-DE67-7E0F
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
