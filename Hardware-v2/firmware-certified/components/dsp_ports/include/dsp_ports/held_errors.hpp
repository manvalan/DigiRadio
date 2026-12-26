// uses-cert: stamp-file GOLD A426-AD29-B97B-317C
/// @file
/// The held sounds of the DSP task, as the services name them.
#pragma once

#include <optional>

#include "dsp/dsp_error.hpp"
#include "svc/sound_profile_sink.hpp"
#include "svc/source_ports.hpp"

namespace dsp_ports {

/// The Held error of a cause that is a held sound; nothing for any other.
[[nodiscard]] std::optional<svc::SourceError> heldSourceErrorOf(
    dsp::DspError cause) noexcept;

/// The Held error of the sink for a held sound; nothing for any other.
[[nodiscard]] std::optional<svc::SinkError> heldSinkErrorOf(
    dsp::DspError cause) noexcept;

}  // namespace dsp_ports
