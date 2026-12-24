// uses-cert: stamp-file GOLD 49EF-44A6-63F0-2FC2
/// @file
/// Mute of the services over the DSP source mute.
#pragma once

#include <expected>

#include "dsp/audio_mailbox.hpp"
#include "svc/source_ports.hpp"

namespace dsp_ports {

/// Mute over the DSP task.
// uses-cert: stamp GOLD 0F88-0110-5F52-B65E
class MuteAdapter final : public svc::IMute {
public:
    /// The mailbox of the DSP task must outlive the adapter.
    // uses-cert: stamp GOLD 93DC-C5C1-4AEC-7B10
    explicit MuteAdapter(dsp::AudioMailbox& mailbox) noexcept
        : mailbox_(mailbox) {}

    /// AnalogOff without the supply, MuteFailed on any other failure.
    [[nodiscard]] std::expected<void, svc::SourceError> mute() override;

    /// AnalogOff without the supply, UnmuteFailed on any other failure.
    [[nodiscard]] std::expected<void, svc::SourceError> unmute() override;

private:
    std::expected<void, svc::SourceError> send(
        dsp::AudioCommand command, svc::SourceError otherwise);

    dsp::AudioMailbox& mailbox_;
};

}  // namespace dsp_ports
