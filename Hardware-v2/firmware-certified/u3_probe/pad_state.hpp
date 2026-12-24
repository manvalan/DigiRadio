// uses-cert: stamp-file GOLD A832-0EC7-5AB4-9FDF
/// @file
/// Reads the registers of the pad of DO. Target only.
#pragma once

#include <cstdint>

#include "probe_record.hpp"

namespace u3probe {

/// The IO_MUX register of GPIO55 and the GPIO routed to this input signal.
[[nodiscard]] PadState readPadState(std::uint32_t inputSignal) noexcept;

}  // namespace u3probe
