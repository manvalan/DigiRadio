// uses-cert: stamp-file GOLD CED3-95B5-8AD4-822A
/// @file
/// Query of the cells of an EQ stage against the words meant for them.
#pragma once

#include <cstdint>
#include <expected>

#include "dsp/adau_bus.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/eq_words.hpp"

namespace dsp {

/// ReadbackMismatch unless the cells from `cell` hold the words; a bus error
/// is passed on.
[[nodiscard]] std::expected<void, DspError> verifyStage(
    IAdauBus& bus, std::uint16_t cell, const EqWords& words);

}  // namespace dsp
