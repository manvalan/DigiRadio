// uses-cert: stamp-file GOLD ECD7-FCB0-A5BF-C6F6
/// @file
/// Translation between the audio profile of the HTTP layer and the DSP
/// values.

#include "dsp_ports/profile_mapping.hpp"

#include <array>
#include <utility>

#include "dsp/audio_constants.hpp"
#include "dsp_ports/dsp_ports_constants.hpp"

namespace dsp_ports {

namespace {

/// Name the app gives the selector input, if it has one.
// uses-cert: stamp GOLD 8512-4874-F4C0-45BC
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
// uses-cert: stamp GOLD 0824-5626-B95B-7F40
double shownVolume(double chipDb)
{
    return chipDb < dsp::kMinVolumeDb ? kShownSilenceDb : chipDb;
}

}  // namespace

// uses-cert: stamp GOLD 2D5F-64DE-09E0-DC71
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

// uses-cert: stamp GOLD 50CE-1754-DAC1-D986
bool canApply(const api::MasterView& master)
{
    return master.leftDb == master.rightDb
        && master.leftDb <= dsp::kMaxVolumeDb;
}

// uses-cert: stamp GOLD 3F62-A6D6-3FE4-CC44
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

namespace {

/// The failures of a held sound, in the order of the Held errors.
constexpr std::array kHeldFailures{api::PortFailure::HeldStopping,
    api::PortFailure::HeldSleepFade, api::PortFailure::HeldDspDownload,
    api::PortFailure::HeldOta, api::PortFailure::HeldRestart,
    api::PortFailure::HeldStandby};

static_assert(kHeldFailures.size()
                  == std::to_underlying(dsp::DspError::HeldStandby)
                      - std::to_underlying(dsp::DspError::HeldStopping) + 1,
              "every held error needs its failure");

/// The held failure of a Held error; Rejected for any other cause.
// uses-cert: stamp GOLD BE30-0295-6D3E-25B3
api::PortFailure heldOrRejected(dsp::DspError cause)
{
    if (cause < dsp::DspError::HeldStopping) {
        return api::PortFailure::Rejected;
    }
    return kHeldFailures.at(std::to_underlying(cause)
        - std::to_underlying(dsp::DspError::HeldStopping));
}

}  // namespace

// uses-cert: stamp GOLD 0F0E-5595-E828-1CE6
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
        return heldOrRejected(cause);
    }
}

}  // namespace dsp_ports
