// uses-cert: stamp-file GOLD 20CA-EBC7-A283-15ED
/// @file
/// The detail of a reading of the DSP, with the words of the chip.
#pragma once

#include <array>
#include <optional>
#include <string_view>

#include "diag/diag_check.hpp"
#include "dsp/chip_words.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/optical_state.hpp"

namespace dsp_ports {

/// What one status says, before it is stamped with its instant.
// uses-cert: stamp GOLD 851F-8AC9-FA7F-1BF2
struct DspVerdict {
    /// What happened.
    diag::Outcome outcome;
    /// Words about it.
    std::string_view detail;
    /// The cause of a failure.
    std::optional<dsp::DspError> cause{};
};

/// What a detail may add to the verdict.
// uses-cert: stamp GOLD 18AC-D4C2-C506-B526
struct DspDetailFacts {
    /// The words of the chip.
    const dsp::ChipWords& words;
    /// What the optical output is known to be, if anybody switches it.
    std::optional<dsp::mixer::OpticalState> optical{};
};

/// The text of a detail, NUL terminated.
using DspDetail = std::array<char, diag::kDetailSize>;

/// The detail of the verdict. A pass is followed by " prog=" and the first
/// digits of the SHA-256 of the program image of the firmware, and by
/// " optical=unknown" when the optical transmitter did not confirm. A core that
/// is not running and a PLL that is not locked are followed by
/// " status=0x.... pll=0x....", a word that was not read as "----"; with
/// neither word, the detail stays alone.
[[nodiscard]] DspDetail detailOf(
    const DspVerdict& verdict, const DspDetailFacts& facts);

}  // namespace dsp_ports
