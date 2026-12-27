// uses-cert: stamp-file GOLD F2FA-4227-BD72-5493
/// @file
/// Translation between the audio profile of the HTTP layer and the DSP
/// values. Pure functions: no mailbox, no snapshot, no bus.
#pragma once

#include <chrono>
#include <expected>

#include "api/audio_control.hpp"
#include "api/audio_views.hpp"
#include "api/port_failure.hpp"
#include "dsp/audio_settings.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp_ports/sound_section.hpp"
#include "svc/audio_source.hpp"

namespace dsp_ports {

/// The profile the app sees for these settings, this chosen source and this
/// sound. A silent chip is shown as kShownSilenceDb.
[[nodiscard]] api::AudioProfileView profileOf(
    const dsp::AudioSettings& settings, svc::AudioSource chosen,
    const SoundView& sound);

/// The source of the app for a chosen source; FM and DAB are the radio.
[[nodiscard]] api::AudioSource shownSource(svc::AudioSource chosen);

/// True when the device can do this volume: equal channels not above
/// dsp::kMaxVolumeDb. Below dsp::kMinVolumeDb it is silence.
[[nodiscard]] bool canApply(const api::MasterView& master);

/// Selector input of a source of the app.
[[nodiscard]] dsp::SourceIndex inputOf(api::AudioSource source);

/// The selector inputs of a request: the chosen source's and the asked one.
// uses-cert: stamp GOLD E218-1B9B-C070-7319
struct SourceRoute {
    /// Input of the chosen source.
    dsp::SourceIndex from;
    /// Input the request asks for.
    dsp::SourceIndex to;

    /// Whether the request has to set the selector.
    // uses-cert: stamp GOLD A4A1-8B11-FC87-CAE9
    [[nodiscard]] bool changes() const { return from != to; }
};

/// The second wait for the bands of a request: kNoConfirmTimeout when it
/// changes the source, by its own selector command or by ending on another
/// one, kProfileSameSourceConfirmTimeout when it does not.
[[nodiscard]] std::chrono::milliseconds confirmPatienceFor(
    const SourceRoute& route, api::SourceAfter after);

/// What the HTTP layer is told about a failed command.
[[nodiscard]] api::PortFailure portFailureOf(dsp::DspError cause);

}  // namespace dsp_ports
