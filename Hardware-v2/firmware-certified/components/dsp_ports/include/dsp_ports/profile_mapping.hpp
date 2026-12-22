// uses-cert: stamp-file GOLD 7F71-EE32-9E0A-A557
/// @file
/// Translation between the audio profile of the HTTP layer and the DSP
/// values. Pure functions: no mailbox, no snapshot, no bus.
#pragma once

#include <expected>

#include "api/audio_views.hpp"
#include "api/port_failure.hpp"
#include "dsp/audio_settings.hpp"
#include "dsp/dsp_error.hpp"

namespace dsp_ports {

/// The profile the app sees for these settings, with the fixed equalizer
/// and enhancements. Unavailable for an input the app has no name for.
[[nodiscard]] std::expected<api::AudioProfileView, api::PortFailure>
profileOf(const dsp::AudioSettings& settings);

/// True when the device can do all the profile asks: equal channels not
/// above full volume, and the fixed equalizer and enhancements (locked is
/// not read).
[[nodiscard]] bool canApply(const api::AudioProfileView& profile);

/// Selector input of a source of the app.
[[nodiscard]] dsp::SourceIndex inputOf(api::AudioSource source);

/// What the HTTP layer is told about a failed command.
[[nodiscard]] api::PortFailure portFailureOf(dsp::DspError cause);

}  // namespace dsp_ports
