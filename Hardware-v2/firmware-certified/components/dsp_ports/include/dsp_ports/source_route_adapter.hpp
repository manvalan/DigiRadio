// uses-cert: stamp-file GOLD 5C08-319E-CF17-1F81
/// @file
/// Routes a source of the services to the DSP selector.
#pragma once

#include <expected>

#include "dsp/audio_mailbox.hpp"
#include "svc/source_ports.hpp"

namespace dsp_ports {

/// Source route over the DSP task. It does not mute: the DSP task crosses
/// from the old input to the new one (svc::Crossfade is the selector's
/// policy).
// uses-cert: stamp GOLD 5330-CE2E-E14D-6E70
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
