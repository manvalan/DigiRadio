// uses-cert: stamp-file GOLD CF8F-C477-C94F-D8C4
/// @file
/// A reading of the DSP whose detail ends with the words of the chip.

#include "dsp_ports/dsp_words_reading.hpp"

#include <array>
#include <cstdio>
#include <optional>
#include <utility>

#include "dsp_ports/dsp_diag_constants.hpp"

namespace dsp_ports {

namespace {

using WordText = std::array<char, kDspWordTextSize>;

/// One word as it is told.
template <class Word>
// uses-cert: stamp GOLD 7931-4C92-9A15-A343
WordText textOf(const std::optional<Word>& word)
{
    WordText text{};
    if (word) {
        std::snprintf(text.data(), text.size(), kDspWordFormat,
            static_cast<unsigned>(std::to_underlying(*word)));
    } else {
        std::snprintf(text.data(), text.size(), "%s", kDspUnreadWord);
    }
    return text;
}

}  // namespace

// uses-cert: stamp GOLD BC70-E0B4-FC25-7647
diag::Reading makeWordsReading(const DspVerdict& verdict,
    const dsp::ChipWords& words, std::uint32_t takenAtMs)
{
    if (!words.status && !words.pll) {
        return diag::makeReading(verdict.outcome, verdict.detail, takenAtMs);
    }
    std::array<char, diag::kDetailSize> text{};
    std::snprintf(text.data(), text.size(), kDspWordsFormat,
        static_cast<int>(verdict.detail.size()), verdict.detail.data(),
        textOf(words.status).data(), textOf(words.pll).data());
    return diag::makeReading(verdict.outcome, text.data(), takenAtMs);
}

}  // namespace dsp_ports
