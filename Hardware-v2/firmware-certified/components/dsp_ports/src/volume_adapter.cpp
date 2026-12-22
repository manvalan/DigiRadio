// uses-cert: stamp-file GOLD 62DF-1EFC-9D6E-5C38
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
    dsp::DspError::CoreNotRunning, dsp::DspError::Busy};

/// Failures that mean no answer came in time.
constexpr std::array kTimeoutCauses{
    dsp::DspError::Timeout, dsp::DspError::OutcomeUnknown};

/// What the services are told about a failed command.
// uses-cert: stamp GOLD 7171-547C-A416-2CA1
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
// uses-cert: stamp GOLD 013B-94FF-E6E9-7C03
double decibelsOf(core::VolumeLevel volume)
{
    using Tenth = core::ddB::Scale;
    return static_cast<double>(volume.value().value() * Tenth::num)
        / Tenth::den;
}

}  // namespace

// uses-cert: stamp GOLD 42E4-863C-999B-9291
std::expected<void, svc::VolumeError> VolumeAdapter::setVolume(
    core::VolumeLevel volume)
{
    return carryOut(mailbox_, dsp::SetVolumeDb{decibelsOf(volume)},
                    kVolumeTimeout)
        .transform_error(volumeErrorOf);
}

}  // namespace dsp_ports
