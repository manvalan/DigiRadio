// uses-cert: stamp-file GOLD 2DB1-1378-1C91-4956
/// @file
/// The 8.24 words of a biquad as the cells of an EQ stage hold them.

#include "dsp/eq_words.hpp"

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <limits>

#include "dsp/dsp_constants.hpp"
#include "dsp/fixed_point.hpp"

namespace dsp {

namespace {

/// The 8.24 word of a coefficient; refuses one that reaches a limit.
// uses-cert: stamp GOLD 1B2B-EF72-6A92-3964
std::expected<std::int32_t, DspError> exactWord(double coefficient)
{
    using Limits = std::numeric_limits<std::int32_t>;
    const auto word = toFixed824(coefficient);
    if (word && (*word == Limits::max() || *word == Limits::min())) {
        return std::unexpected(DspError::BadArgument);
    }
    return word;
}

/// True when both poles are inside the unit circle, judged on the words the
/// core will run: |a2| < 1 and |a1| < 1 - a2, the feedback being added.
// uses-cert: stamp GOLD 4343-70D4-6BA8-4ED3
bool stable(const EqWords& words)
{
    constexpr std::int64_t kOne = std::int64_t{1} << kFixedFractionBits;
    const std::int64_t a1 = words[kEqSlotA1];
    const std::int64_t a2 = words[kEqSlotA2];
    return std::abs(a2) < kOne && std::abs(a1) < kOne - a2;
}

}  // namespace

// uses-cert: stamp GOLD DC5D-4023-35A0-563E
std::expected<EqWords, DspError> eqWords(const Biquad& filter)
{
    std::array<double, kEqCoefficientCount> ordered{};
    ordered[kEqSlotB0] = filter.b0;
    ordered[kEqSlotB1] = filter.b1;
    ordered[kEqSlotB2] = filter.b2;
    ordered[kEqSlotA1] = filter.a1;
    ordered[kEqSlotA2] = filter.a2;
    EqWords words{};
    for (std::size_t slot = 0; slot < words.size(); ++slot) {
        const auto word = exactWord(ordered[slot]);
        if (!word) {
            return std::unexpected(word.error());
        }
        words[slot] = *word;
    }
    if (!stable(words)) {
        return std::unexpected(DspError::Unstable);
    }
    return words;
}

}  // namespace dsp
