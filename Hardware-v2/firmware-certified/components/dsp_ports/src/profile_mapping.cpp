// uses-cert: stamp-file GOLD F92A-08EE-0B67-302E
/// @file
/// Translation between the audio profile of the HTTP layer and the DSP
/// values.

#include "dsp_ports/profile_mapping.hpp"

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

/// Volume of the app for the volume of the chip.
// uses-cert: stamp GOLD D7FB-C732-9CD5-12F2
double shownVolume(double chipDb)
{
    return chipDb < dsp::kMinVolumeDb ? kShownSilenceDb : chipDb;
}

}  // namespace

// uses-cert: stamp GOLD C316-8F57-B7E5-45DE
std::expected<api::AudioProfileView, api::PortFailure> profileOf(
    const dsp::AudioSettings& settings, const SoundView& sound)
{
    return sourceOf(settings.source)
        .transform([&settings, &sound](api::AudioSource source) {
            return api::AudioProfileView{
                source,
                {shownVolume(settings.volumeDb),
                 shownVolume(settings.volumeDb)},
                sound.eq,
                sound.enhancements};
        });
}

// uses-cert: stamp GOLD 6F76-444F-795D-D071
bool canApply(const api::MasterView& master)
{
    return master.leftDb == master.rightDb
        && master.leftDb <= dsp::kMaxVolumeDb;
}

// uses-cert: stamp GOLD EFD4-DB04-AD61-7C5D
dsp::SourceIndex inputOf(api::AudioSource source)
{
    switch (source) {
    case api::AudioSource::Bluetooth:
        return dsp::SourceIndex::Bluetooth;
    case api::AudioSource::Beep:
        return dsp::SourceIndex::Beep;
    case api::AudioSource::Esp32:
        return dsp::SourceIndex::Esp32;
    case api::AudioSource::Radio:
        break;
    }
    return dsp::SourceIndex::Radio;
}

// uses-cert: stamp GOLD A2C9-787E-46C7-2FE9
api::PortFailure portFailureOf(dsp::DspError cause)
{
    switch (cause) {
    case dsp::DspError::NotPowered:
        return api::PortFailure::AnalogOff;
    case dsp::DspError::Timeout:
    case dsp::DspError::OutcomeUnknown:
        return api::PortFailure::Timeout;
    case dsp::DspError::Busy:
    case dsp::DspError::ForeignProgram:
        return api::PortFailure::Unavailable;
    default:
        return api::PortFailure::Rejected;
    }
}

}  // namespace dsp_ports
