// uses-cert: stamp-file GOLD 01AB-4D86-485D-1C40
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

/// The slots of the two probe jobs. Both must outlive the probe.
// uses-cert: stamp GOLD F25B-40D5-EFB5-7914
struct ProbeSlots {
    /// Of the MeterProbeJob.
    dsp::ProbeSlot& meter;
    /// Of the SpdifProbeJob.
    dsp::SpdifSlot& spdif;
};

/// Measures go through the slots of the probe jobs, commands through the
/// mailbox. It never touches the bus.
// uses-cert: stamp GOLD 1D21-C9F1-2A3D-5C21
class DspLineProbe final : public dsp::IDspLineProbe {
public:
    /// The link and the slots must outlive the probe.
    // uses-cert: stamp GOLD 64CF-C9AE-6D59-F3FA
    DspLineProbe(DspLink link, ProbeSlots slots) noexcept
        : link_(link), slots_(slots) {}

    /// From the status published last.
    [[nodiscard]] std::expected<dsp::DspRestorePoint, dsp::DspBlocked>
    restorePoint() const override;

    /// From the status published last.
    [[nodiscard]] std::expected<void, dsp::DspBlocked>
    programReady() const override;

    /// Posts the measure in the slot.
    [[nodiscard]] std::expected<dsp::ProbeSlot::Ticket, dsp::ProbeError> arm(
        const dsp::ProbeRequest& asked) override;

    /// Waits for the answer of the slot.
    [[nodiscard]] std::expected<dsp::StereoLevel, dsp::ProbeError> collect(
        dsp::ProbeSlot::Ticket ticket,
        core::Delay<core::ms> timeout) override;

    /// Posts the check in the other slot and waits for it.
    [[nodiscard]] std::expected<dsp::SpdifState, dsp::ProbeError> checkSpdif(
        core::Delay<core::ms> timeout) override;

    /// Sends the SelectTestSignal path command.
    [[nodiscard]] std::expected<void, dsp::ProbeError> setTestSignal(
        dsp::TestSignal signal) override;

    /// Sends the SetOutputMute path command.
    [[nodiscard]] std::expected<void, dsp::ProbeError> setOutputMute(
        dsp::MuteState state) override;

    /// Sends the ReloadProgram command.
    [[nodiscard]] std::expected<void, dsp::ProbeError>
    reloadProgram() override;

private:
    std::expected<void, dsp::ProbeError> send(dsp::AudioCommand wanted);

    DspLink link_;
    ProbeSlots slots_;
};

}  // namespace dsp_ports
