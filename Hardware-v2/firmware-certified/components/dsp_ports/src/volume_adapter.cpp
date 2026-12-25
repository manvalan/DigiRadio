// uses-cert: stamp-file GOLD ACF2-4765-65DB-E63A
/// @file
/// Volume of the services over the DSP task.

#include "dsp_ports/volume_adapter.hpp"

#include <algorithm>
#include <array>

#include "dsp/audio_command.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp_ports/command_call.hpp"
#include "dsp_ports/dsp_ports_constants.hpp"

namespace dsp_ports {

namespace {

/// Failures that mean the volume cannot be set now.
constexpr std::array kNotReadyCauses{dsp::DspError::NotPowered,
    dsp::DspError::CoreNotRunning, dsp::DspError::Busy,
    dsp::DspError::HeldStopping, dsp::DspError::HeldSleepFade,
    dsp::DspError::HeldDspDownload, dsp::DspError::HeldOta,
    dsp::DspError::HeldRestart, dsp::DspError::HeldStandby};

/// Failures that mean no answer came in time.
constexpr std::array kTimeoutCauses{
    dsp::DspError::Timeout, dsp::DspError::OutcomeUnknown};

/// What the services are told about a failed command.
// uses-cert: stamp GOLD 0B3B-AA94-073C-8831
svc::VolumeError volumeErrorOf(dsp::DspError cause)
{
    if (std::ranges::contains(kNotReadyCauses, cause)) {
        return svc::VolumeError::NotReady;
    }
    return std::ranges::contains(kTimeoutCauses, cause)
        ? svc::VolumeError::Timeout
        : svc::VolumeError::Failed;
}

/// The level in dB, the unit of the volume command.
// uses-cert: stamp GOLD 4C4B-0C4B-30EF-F00C
double decibelsOf(core::VolumeLevel volume)
{
    using Tenth = core::ddB::Scale;
    return static_cast<double>(volume.value().value() * Tenth::num)
        / Tenth::den;
}

}  // namespace

// uses-cert: stamp GOLD E755-A099-E61F-38D2
std::expected<void, svc::VolumeError> VolumeAdapter::setVolume(
    core::VolumeLevel volume)
{
    return carryOut(mailbox_, dsp::SetVolumeDb{decibelsOf(volume)},
                    kVolumeTimeout)
        .transform_error(volumeErrorOf);
}

}  // namespace dsp_ports
