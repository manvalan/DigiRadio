// uses-cert: stamp-file GOLD 749B-1480-A5B6-923C
/// @file
/// The check of the S/PDIF transmitter asked to the DSP task.
#pragma once

#include <cstdint>
#include <expected>

#include "dsp/dsp_error.hpp"
#include "dsp/request_slot.hpp"

namespace dsp {

/// Check the transmitter registers; it has nothing to say.
// uses-cert: stamp GOLD 4F61-77A6-4599-82CB
struct SpdifRequest {};

/// What the registers hold against what the program downloads.
enum class SpdifState : std::uint8_t { AsProgrammed, Different };

/// The state, or why the chip gave none.
using SpdifAnswer = std::expected<SpdifState, DspError>;

/// Room for one check between a caller and the DSP task.
using SpdifSlot = RequestSlot<SpdifRequest, SpdifAnswer>;

}  // namespace dsp
