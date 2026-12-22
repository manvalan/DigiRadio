// uses-cert: stamp-file GOLD C8E8-31C5-6E8B-C059
/// @file
/// Query of one parameter cell of the chip. It writes nothing.
#pragma once

#include <cstdint>
#include <expected>

#include "dsp/adau_bus.hpp"
#include "dsp/dsp_error.hpp"

namespace dsp {

/// The word a cell holds; a bus error is passed on.
[[nodiscard]] std::expected<std::int32_t, DspError> readCellWord(
    IAdauBus& bus, std::uint16_t cell);

}  // namespace dsp
