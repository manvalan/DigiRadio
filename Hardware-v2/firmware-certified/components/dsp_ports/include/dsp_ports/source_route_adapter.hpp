// uses-cert: stamp-file GOLD 5458-2AB8-7A80-4196
/// @file
/// Routes a source of the services to the DSP selector.
#pragma once

#include <expected>

#include "dsp/audio_mailbox.hpp"
#include "svc/source_ports.hpp"

namespace dsp_ports {

/// Selector input that carries the source; the tuner is the radio input.
[[nodiscard]] dsp::SourceIndex dspSourceOf(svc::AudioSource source);

/// Source route over the DSP task. It does not mute: the DSP task crosses
/// from the old input to the new one (svc::Crossfade is the selector's
/// policy).
// uses-cert: stamp GOLD ABDE-AA7D-ABFC-F00A
class SourceRouteAdapter final : public svc::ISourceRoute {
public:
    /// The mailbox of the DSP task must outlive the adapter.
    // uses-cert: stamp GOLD 65F1-FEB6-41EA-CDA5
    explicit SourceRouteAdapter(dsp::AudioMailbox& mailbox) noexcept
        : mailbox_(mailbox) {}

    /// Fm and Dab use the radio input. AnalogOff without the supply,
    /// RouteFailed on any other failure.
    [[nodiscard]] std::expected<void, svc::SourceError> route(
        svc::AudioSource source) override;

private:
    dsp::AudioMailbox& mailbox_;
};

}  // namespace dsp_ports
