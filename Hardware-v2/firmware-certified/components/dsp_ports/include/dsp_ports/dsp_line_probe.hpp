// uses-cert: stamp-file GOLD 35EA-4F91-545D-7EB2
/// @file
/// The line probe over the DSP task.
#pragma once

#include <expected>

#include "dsp/audio_mailbox.hpp"
#include "dsp/audio_snapshot.hpp"
#include "dsp/line_probe.hpp"

namespace dsp_ports {

/// How the DSP task is commanded and read. Both must outlive the probe.
// uses-cert: stamp GOLD 9BA4-A8DC-7967-ABB5
struct DspLink {
    /// Commands of the DSP task.
    dsp::AudioMailbox& mailbox;
    /// Its published status.
    const dsp::AudioSnapshot& snapshot;
};

/// Measures go through the slot of the MeterProbeJob, commands through the
/// mailbox. It never touches the bus.
// uses-cert: stamp GOLD 1888-30EA-83EF-8928
class DspLineProbe final : public dsp::IDspLineProbe {
public:
    /// The link and the slot must outlive the probe.
    // uses-cert: stamp GOLD 69BA-45E5-D3CD-6F97
    DspLineProbe(DspLink link, dsp::ProbeSlot& slot) noexcept
        : link_(link), slot_(slot) {}

    /// From the status published last.
    [[nodiscard]] std::expected<dsp::DspRestorePoint, dsp::DspBlocked>
    restorePoint() const override;

    /// Posts the measure in the slot.
    [[nodiscard]] std::expected<dsp::ProbeSlot::Ticket, dsp::ProbeError> arm(
        const dsp::ProbeRequest& asked) override;

    /// Waits for the answer of the slot.
    [[nodiscard]] std::expected<dsp::StereoLevel, dsp::ProbeError> collect(
        dsp::ProbeSlot::Ticket ticket,
        core::Delay<core::ms> timeout) override;

    /// Sends the SelectTestSignal path command.
    [[nodiscard]] std::expected<void, dsp::ProbeError> setTestSignal(
        dsp::TestSignal signal) override;

    /// Sends the SetOutputMute path command.
    [[nodiscard]] std::expected<void, dsp::ProbeError> setOutputMute(
        dsp::MuteState state) override;

private:
    std::expected<void, dsp::ProbeError> send(const dsp::PathCommand& wanted);

    DspLink link_;
    dsp::ProbeSlot& slot_;
};

}  // namespace dsp_ports
