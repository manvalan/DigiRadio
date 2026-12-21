// uses-cert: stamp-file GOLD AA09-418D-C79D-0AE4
/// @file
/// The 8.24 words of a biquad as the cells of an EQ stage hold them.

#include "dsp/eq_words.hpp"

#include <cstddef>
#include <cstdint>
#include <limits>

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

}  // namespace

// uses-cert: stamp GOLD 1EA1-5A5A-94E8-7F6D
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
    return words;
}

}  // namespace dsp
