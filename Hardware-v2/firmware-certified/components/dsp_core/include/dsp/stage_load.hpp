// uses-cert: stamp-file GOLD 98A7-5977-5B71-8A91
/// @file
/// The words of an EQ stage into its cells.
#pragma once

#include <cstdint>
#include <expected>

#include "dsp/adau_bus.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/eq_words.hpp"
#include "dsp/safeload_writer.hpp"

namespace dsp {

/// What a stage is loaded with. Both must outlive the load.
// uses-cert: stamp GOLD A431-B6DC-E229-9A18
struct StagePorts {
    /// Writer of the words.
    SafeloadWriter& writer;
    /// Where they are read back.
    IAdauBus& bus;
};

/// One stage in one safeload from `cell`, then read back: ReadbackMismatch
/// unless the cells hold the words. A bus error is passed on.
[[nodiscard]] std::expected<void, DspError> loadStage(
    const StagePorts& ports, std::uint16_t cell, const EqWords& words);

}  // namespace dsp
