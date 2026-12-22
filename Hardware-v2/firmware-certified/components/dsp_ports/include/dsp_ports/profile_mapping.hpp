// uses-cert: stamp-file GOLD EAEE-9D3B-9A34-EBC4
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

namespace dsp_ports {

/// The profile the app sees for these settings and this sound.
/// A silent chip is shown as kShownSilenceDb. Unavailable for an input the
/// app has no name for.
[[nodiscard]] std::expected<api::AudioProfileView, api::PortFailure>
profileOf(const dsp::AudioSettings& settings, const SoundView& sound);

/// True when the device can do this volume: equal channels not above
/// dsp::kMaxVolumeDb. Below dsp::kMinVolumeDb it is silence.
[[nodiscard]] bool canApply(const api::MasterView& master);

/// Selector input of a source of the app.
[[nodiscard]] dsp::SourceIndex inputOf(api::AudioSource source);

/// What the HTTP layer is told about a failed command.
[[nodiscard]] api::PortFailure portFailureOf(dsp::DspError cause);

}  // namespace dsp_ports
