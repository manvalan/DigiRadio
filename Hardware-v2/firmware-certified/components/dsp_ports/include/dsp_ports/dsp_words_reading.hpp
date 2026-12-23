// uses-cert: stamp-file GOLD 19DC-DC88-0A03-5132
/// @file
/// A reading of the DSP whose detail ends with the words of the chip.
#pragma once

#include <cstdint>
#include <optional>
#include <string_view>

#include "diag/diag_check.hpp"
#include "dsp/chip_words.hpp"
#include "dsp/dsp_error.hpp"

namespace dsp_ports {

/// What the reading says, before it is stamped with its instant.
// uses-cert: stamp GOLD 6954-D802-E3DD-33BB
struct DspVerdict {
    /// What happened.
    diag::Outcome outcome;
    /// Words about it.
    std::string_view detail;
    /// The cause of a failure.
    std::optional<dsp::DspError> cause{};
};

/// The detail followed by " status=0x.... pll=0x....", a word that was not
/// read as "----". With neither word, the detail alone.
[[nodiscard]] diag::Reading makeWordsReading(const DspVerdict& verdict,
    const dsp::ChipWords& words, std::uint32_t takenAtMs);

}  // namespace dsp_ports
