// uses-cert: stamp-file GOLD C8CF-C21A-1597-BF2F
/// @file
/// Translation between the audio profile of the HTTP layer and the DSP
/// values. Pure functions: no mailbox, no snapshot, no bus.
#pragma once

#include <expected>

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

/// What the HTTP layer is told about a failed command.
[[nodiscard]] api::PortFailure portFailureOf(dsp::DspError cause);

}  // namespace dsp_ports
