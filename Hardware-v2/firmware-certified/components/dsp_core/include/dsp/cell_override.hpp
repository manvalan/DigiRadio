// uses-cert: stamp-file GOLD 391F-4275-F34E-736D
/// @file
/// Replacement of the start word of a pair of parameter cells of the DSP
/// program image.
#pragma once

#include <cstdint>
#include <expected>
#include <span>

#include "dsp/dsp_error.hpp"
#include "dsp/param_word.hpp"
#include "dsp/program_image.hpp"
#include "dsp/safeload_writer.hpp"

namespace dsp {

/// The loader sends `word` wherever the program writes one of the two cells;
/// the value of the image never reaches the chip.
// uses-cert: stamp GOLD C214-5AC9-BE4D-00F7
struct CellOverride {
    /// Left and right cell.
    StereoCells cells;
    /// Word both start with.
    ParamWord word;
};

/// Puts the word into each cell that the block, written at `first`, reaches.
void applyCellOverride(std::span<std::uint8_t> block, std::uint16_t first,
    const CellOverride& replacement);

/// Passes only when the image writes both cells; the loader would otherwise
/// ignore the replacement silently. Else DspError::BadImage.
[[nodiscard]] std::expected<void, DspError> checkImageSetsCells(
    const ProgramImage& image, const StereoCells& cells);

}  // namespace dsp
