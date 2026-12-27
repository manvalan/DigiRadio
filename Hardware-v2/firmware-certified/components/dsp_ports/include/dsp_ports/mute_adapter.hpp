// uses-cert: stamp-file GOLD B9B0-2031-DB5B-BF3F
/// @file
/// Mute of the services over the DSP source mute.
#pragma once

#include <expected>

#include "dsp/audio_mailbox.hpp"
#include "svc/source_ports.hpp"

namespace dsp_ports {

/// Mute over the DSP task.
// uses-cert: stamp GOLD 03D5-3231-0994-89F4
class MuteAdapter final : public svc::IMute {
public:
    /// The mailbox of the DSP task must outlive the adapter.
    // uses-cert: stamp GOLD 93DC-C5C1-4AEC-7B10
    explicit MuteAdapter(dsp::AudioMailbox& mailbox) noexcept
        : mailbox_(mailbox) {}

    /// AnalogOff without the supply, the Held error of a held sound,
    /// MuteFailed on any other failure.
    [[nodiscard]] std::expected<void, svc::SourceError> mute() override;

    /// AnalogOff without the supply, the Held error of a held sound,
    /// UnmuteFailed on any other failure.
    [[nodiscard]] std::expected<void, svc::SourceError> unmute() override;

private:
    std::expected<void, svc::SourceError> send(
        dsp::AudioCommand command, svc::SourceError otherwise);

    dsp::AudioMailbox& mailbox_;
};

}  // namespace dsp_ports
