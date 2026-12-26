// uses-cert: stamp-file GOLD B4AB-4B29-2EC9-1424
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

/// What the pass says of the optical output: nothing of a confirmed one.
// uses-cert: stamp GOLD CDE0-CF98-BA62-6DDA
const char* opticalWord(const std::optional<dsp::mixer::OpticalState>& held)
{
    if (held == dsp::mixer::OpticalState::Unknown) {
        return kDspOpticalInDoubt;
    }
    return held == dsp::mixer::OpticalState::Refused ? kDspOpticalRefused
                                                     : "";
}

/// The pass: the program the firmware holds, and an optical output that is
/// in doubt or was refused.
// uses-cert: stamp GOLD 4EA8-E6C8-1B47-920C
void tellPass(
    DspDetail& text, std::string_view detail, const DspDetailFacts& facts)
{
    std::snprintf(text.data(), text.size(), kDspProgramFormat,
        static_cast<int>(detail.size()), detail.data(), kDspProgramDigits,
        dsp::kImageV6Sha256.data(), opticalWord(facts.optical));
}

}  // namespace

// uses-cert: stamp GOLD F036-26BF-B3AD-41D1
DspDetail detailOf(const DspVerdict& verdict, const DspDetailFacts& facts)
{
    const dsp::ChipWords& words = facts.words;
    DspDetail text{};
    const int length = static_cast<int>(verdict.detail.size());
    if (verdict.outcome == diag::Outcome::Passed) {
        tellPass(text, verdict.detail, facts);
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
