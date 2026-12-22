// uses-cert: stamp-file GOLD 8B21-02A0-1E3B-EFD7
/// @file
/// Translation between the audio profile of the HTTP layer and the DSP
/// values.

#include "dsp_ports/profile_mapping.hpp"

#include <algorithm>

#include "dsp/audio_constants.hpp"
#include "dsp_ports/dsp_ports_constants.hpp"

namespace dsp_ports {

namespace {

/// Name the app gives the selector input, if it has one.
// uses-cert: stamp GOLD C95D-A622-0FF3-5C96
std::expected<api::AudioSource, api::PortFailure> sourceOf(
    dsp::SourceIndex input)
{
    switch (input) {
    case dsp::SourceIndex::Radio:
        return api::AudioSource::Radio;
    case dsp::SourceIndex::Bluetooth:
        return api::AudioSource::Bluetooth;
    case dsp::SourceIndex::Beep:
        return api::AudioSource::Beep;
    case dsp::SourceIndex::Esp32:
        break;
    }
    return std::unexpected(api::PortFailure::Unavailable);
}

/// True when two bands sound the same; locked is only shown to the app.
// uses-cert: stamp GOLD EC2D-1C1A-3920-F104
bool sameSound(const api::EqBandView& left, const api::EqBandView& right)
{
    return left.gainDb == right.gainDb && left.centerHz == right.centerHz
        && left.q == right.q;
}

/// True for the equalizer and enhancements the device has.
// uses-cert: stamp GOLD 6713-11EA-FC52-26A0
bool keepsFixedSound(const api::AudioProfileView& profile)
{
    return std::ranges::equal(profile.eq, kV5EqBands, sameSound)
        && profile.enhancements.stereoLevel == kV5Enhancements.stereoLevel
        && profile.enhancements.bassLevel == kV5Enhancements.bassLevel;
}

}  // namespace

// uses-cert: stamp GOLD C3E2-D373-3C81-1722
std::expected<api::AudioProfileView, api::PortFailure> profileOf(
    const dsp::AudioSettings& settings)
{
    return sourceOf(settings.source)
        .transform([&settings](api::AudioSource source) {
            return api::AudioProfileView{
                source,
                {settings.volumeDb, settings.volumeDb},
                kV5EqBands,
                kV5Enhancements};
        });
}

// uses-cert: stamp GOLD 0BA2-C54B-828C-85B2
bool canApply(const api::AudioProfileView& profile)
{
    const api::MasterView& master = profile.master;
    return master.leftDb == master.rightDb
        && master.leftDb <= dsp::kMaxVolumeDb && keepsFixedSound(profile);
}

// uses-cert: stamp GOLD EA30-82F6-A974-5C87
dsp::SourceIndex inputOf(api::AudioSource source)
{
    switch (source) {
    case api::AudioSource::Bluetooth:
        return dsp::SourceIndex::Bluetooth;
    case api::AudioSource::Beep:
        return dsp::SourceIndex::Beep;
    case api::AudioSource::Radio:
        break;
    }
    return dsp::SourceIndex::Radio;
}

// uses-cert: stamp GOLD 6387-34CC-C2A9-C59D
api::PortFailure portFailureOf(dsp::DspError cause)
{
    switch (cause) {
    case dsp::DspError::NotPowered:
        return api::PortFailure::AnalogOff;
    case dsp::DspError::Timeout:
    case dsp::DspError::OutcomeUnknown:
        return api::PortFailure::Timeout;
    case dsp::DspError::Busy:
        return api::PortFailure::Unavailable;
    default:
        return api::PortFailure::Rejected;
    }
}

}  // namespace dsp_ports
