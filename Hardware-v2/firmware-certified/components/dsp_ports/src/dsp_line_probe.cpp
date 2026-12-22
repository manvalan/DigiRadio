// uses-cert: stamp-file GOLD 7186-3A41-BDCC-7FBA
/// @file
/// The line probe over the DSP task.

#include "dsp_ports/dsp_line_probe.hpp"

#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>

#include "dsp_ports/command_call.hpp"
#include "dsp_ports/dsp_ports_constants.hpp"

namespace dsp_ports {

namespace {

/// States in which the program is being put on the chip.
constexpr std::array kLoadingStates{dsp::DspState::Booting,
    dsp::DspState::Loading, dsp::DspState::Maintenance};

/// What the caller is told about a slot without an answer.
// uses-cert: stamp GOLD 591B-1371-11FC-11A2
dsp::ProbeError probeErrorOf(dsp::SlotError cause)
{
    return cause == dsp::SlotError::Busy ? dsp::ProbeError::Busy
                                         : dsp::ProbeError::Timeout;
}

/// The level of the chip as a volume; nothing outside the volumes.
// uses-cert: stamp GOLD 9985-7802-902A-6C7B
std::expected<core::VolumeLevel, dsp::DspBlocked> volumeOf(double decibels)
{
    using Tenth = core::ddB::Scale;
    const auto tenths = static_cast<std::int32_t>(
        std::lround(decibels * Tenth::den / Tenth::num));
    return core::VolumeLevel::make(core::Level<core::ddB>{tenths})
        .transform_error([](core::RangeError /*side*/) {
            return dsp::DspBlocked::Unavailable;
        });
}

/// Why this status gives no restore point, if it does not.
// uses-cert: stamp GOLD 1E4B-9BA5-92F2-C060
std::optional<dsp::DspBlocked> blockOf(const dsp::DspSnapshot& status)
{
    if (std::ranges::contains(kLoadingStates, status.state)) {
        return dsp::DspBlocked::Loading;
    }
    if (status.state != dsp::DspState::Running || !status.audio) {
        return dsp::DspBlocked::Unavailable;
    }
    return std::nullopt;
}

}  // namespace

std::expected<dsp::DspRestorePoint, dsp::DspBlocked>
// uses-cert: stamp GOLD 2B19-B378-7257-9016
DspLineProbe::restorePoint() const
{
    const dsp::DspSnapshot status = link_.snapshot.latest();
    if (const auto blocked = blockOf(status)) {
        return std::unexpected(*blocked);
    }
    const dsp::PathState paths = link_.snapshot.latestPaths();
    return volumeOf(status.audio->volumeDb)
        .transform([&paths](core::VolumeLevel volume) {
            return dsp::DspRestorePoint{volume, paths.output, paths.signal};
        });
}

// uses-cert: stamp GOLD D0A9-CB38-0627-C5C2
std::expected<dsp::ProbeSlot::Ticket, dsp::ProbeError> DspLineProbe::arm(
    const dsp::ProbeRequest& asked)
{
    return slots_.meter.post(asked).transform_error(probeErrorOf);
}

// uses-cert: stamp GOLD 2862-14F0-D14E-E8F6
std::expected<dsp::StereoLevel, dsp::ProbeError> DspLineProbe::collect(
    dsp::ProbeSlot::Ticket ticket, core::Delay<core::ms> timeout)
{
    const auto answered =
        slots_.meter.await(ticket, core::toChrono(timeout));
    if (!answered) {
        return std::unexpected(probeErrorOf(answered.error()));
    }
    if (!*answered) {
        return std::unexpected(dsp::ProbeError::Dsp);
    }
    return **answered;
}

// uses-cert: stamp GOLD 8AAA-B25F-51A7-88A2
std::expected<dsp::SpdifState, dsp::ProbeError> DspLineProbe::checkSpdif(
    core::Delay<core::ms> timeout)
{
    const auto answered = slots_.spdif.submit({}, core::toChrono(timeout));
    if (!answered) {
        return std::unexpected(probeErrorOf(answered.error()));
    }
    return answered->transform_error(
        [](dsp::DspError /*cause*/) { return dsp::ProbeError::Dsp; });
}

// uses-cert: stamp GOLD 33DC-FD6A-B9E6-B4A8
std::expected<void, dsp::ProbeError> DspLineProbe::setTestSignal(
    dsp::TestSignal signal)
{
    return send(dsp::SelectTestSignal{signal});
}

// uses-cert: stamp GOLD 5DAD-B034-A55E-2CB0
std::expected<void, dsp::ProbeError> DspLineProbe::setOutputMute(
    dsp::MuteState state)
{
    return send(dsp::SetOutputMute{state});
}

/// Carries out one path command.
// uses-cert: stamp GOLD 3FE5-558A-B81F-5DDE
std::expected<void, dsp::ProbeError> DspLineProbe::send(
    const dsp::PathCommand& wanted)
{
    return carryOut(link_.mailbox, wanted, kCommandTimeout)
        .transform_error([](dsp::DspError cause) {
            const bool late = cause == dsp::DspError::Timeout
                || cause == dsp::DspError::OutcomeUnknown;
            return late ? dsp::ProbeError::Timeout : dsp::ProbeError::Dsp;
        });
}

}  // namespace dsp_ports
