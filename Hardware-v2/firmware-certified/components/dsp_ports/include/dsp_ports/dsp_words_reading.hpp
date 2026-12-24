// uses-cert: stamp-file GOLD 7C26-406A-0F70-0445
/// @file
/// The detail of a reading of the DSP, with the words of the chip.
#pragma once

#include <array>
#include <optional>
#include <string_view>

#include "diag/diag_check.hpp"
#include "dsp/chip_words.hpp"
#include "dsp/dsp_error.hpp"

namespace dsp_ports {

/// What one status says, before it is stamped with its instant.
// uses-cert: stamp GOLD 6954-D802-E3DD-33BB
struct DspVerdict {
    /// What happened.
    diag::Outcome outcome;
    /// Words about it.
    std::string_view detail;
    /// The cause of a failure.
    std::optional<dsp::DspError> cause{};
};

/// The text of a detail, NUL terminated.
using DspDetail = std::array<char, diag::kDetailSize>;

/// The detail of the verdict. A pass is followed by " prog=" and the first
/// digits of the SHA-256 of the program image of the firmware. A core that
/// is not running and a PLL that is not locked are followed by
/// " status=0x.... pll=0x....", a word that was not read as "----"; with
/// neither word, the detail stays alone.
[[nodiscard]] DspDetail detailOf(
    const DspVerdict& verdict, const dsp::ChipWords& words);

}  // namespace dsp_ports
