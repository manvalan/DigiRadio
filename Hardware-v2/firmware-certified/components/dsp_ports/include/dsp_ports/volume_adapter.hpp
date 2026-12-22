// uses-cert: stamp-file GOLD 7151-CC5E-96F0-B710
/// @file
/// Volume of the services over the DSP task.
#pragma once

#include <expected>

#include "dsp/audio_mailbox.hpp"
#include "svc/volume_port.hpp"

namespace dsp_ports {

/// Volume port over the DSP task: one level for both channels, reached by the
/// task's ramp. It never touches the bus and remembers nothing.
// uses-cert: stamp GOLD 18D0-3735-3DB4-12CC
class VolumeAdapter final : public svc::IVolume {
public:
    /// The mailbox of the DSP task must outlive the adapter.
    // uses-cert: stamp GOLD 1C86-2E3E-357E-FA33
    explicit VolumeAdapter(dsp::AudioMailbox& mailbox) noexcept
        : mailbox_(mailbox) {}

    /// Blocks for up to kVolumeTimeout, so it must not be called from the DSP
    /// task. NotReady without the supply, with the core stopped or with no
    /// room for the command; Timeout when no answer came, in which case the
    /// level may or may not have been applied; Failed otherwise, which
    /// includes a program that is not running yet.
    [[nodiscard]] std::expected<void, svc::VolumeError> setVolume(
        core::VolumeLevel volume) override;

private:
    dsp::AudioMailbox& mailbox_;
};

}  // namespace dsp_ports
