// uses-cert: stamp-file GOLD E274-76E1-2A85-CBC7
/// @file
/// The detail of a reading of the DSP, with the words of the chip.

#include "dsp_ports/dsp_words_reading.hpp"

#include <array>
#include <cstdio>
#include <optional>
#include <utility>

#include "dsp/dsp_error.hpp"
#include "dsp/dsp_image_constants.hpp"
#include "dsp_ports/dsp_diag_constants.hpp"

namespace dsp_ports {

namespace {

using WordText = std::array<char, kDspWordTextSize>;

/// One word as it is told.
template <class Word>
// uses-cert: stamp GOLD 0A32-9019-E50B-8DC4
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

/// True for a failure that the words of the chip help to explain.
// uses-cert: stamp GOLD 2AA4-1091-BDD6-BEA0
bool toldByWords(const DspVerdict& verdict)
{
    return verdict.cause == dsp::DspError::CoreNotRunning
        || verdict.cause == dsp::DspError::PllNoLock;
}

}  // namespace

// uses-cert: stamp GOLD 29C2-9EBA-0132-ECE3
DspDetail detailOf(const DspVerdict& verdict, const dsp::ChipWords& words)
{
    DspDetail text{};
    const int length = static_cast<int>(verdict.detail.size());
    if (verdict.outcome == diag::Outcome::Passed) {
        std::snprintf(text.data(), text.size(), kDspProgramFormat, length,
            verdict.detail.data(), kDspProgramDigits,
            dsp::kImageV5Sha256.data());
        return text;
    }
    if (!toldByWords(verdict) || (!words.status && !words.pll)) {
        std::snprintf(text.data(), text.size(), "%.*s", length,
            verdict.detail.data());
        return text;
    }
    std::snprintf(text.data(), text.size(), kDspWordsFormat, length,
        verdict.detail.data(), textOf(words.status).data(),
        textOf(words.pll).data());
    return text;
}

}  // namespace dsp_ports
