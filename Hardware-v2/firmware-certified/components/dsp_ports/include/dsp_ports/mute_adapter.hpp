// uses-cert: stamp-file GOLD 1B1B-65E3-8B27-F2A2
/// @file
/// Mute of the services over the DSP source mute.
#pragma once

#include <expected>

#include "dsp/audio_mailbox.hpp"
#include "svc/source_ports.hpp"

namespace dsp_ports {

/// Mute over the DSP task.
// uses-cert: stamp GOLD 21EB-57EC-7496-7864
class MuteAdapter final : public svc::IMute {
public:
    /// The mailbox of the DSP task must outlive the adapter.
    // uses-cert: stamp GOLD 5D68-2E6B-F9EE-C8E6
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
