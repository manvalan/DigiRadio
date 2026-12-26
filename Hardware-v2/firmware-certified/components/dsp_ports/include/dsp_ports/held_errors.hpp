// uses-cert: stamp-file GOLD 3712-BC90-0907-B44A
/// @file
/// The held sounds of the DSP task, as the services name them.
#pragma once

#include <optional>

#include "dsp/dsp_error.hpp"
#include "svc/source_ports.hpp"

namespace dsp_ports {

/// The Held error of a cause that is a held sound; nothing for any other.
[[nodiscard]] std::optional<svc::SourceError> heldSourceErrorOf(
    dsp::DspError cause) noexcept;

}  // namespace dsp_ports
