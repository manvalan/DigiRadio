// uses-cert: stamp-file GOLD E46F-30B5-643C-B8DF
/// @file
/// The words of one stage that is safe to run. Pure values.
#pragma once

#include <cstdint>
#include <expected>

#include "dsp/biquad.hpp"
#include "dsp/eq_words.hpp"

namespace dsp {

/// Why the coefficients of a stage are refused.
enum class CoeffError : std::uint8_t {
    /// A pole is not strictly inside the unit circle.
    Unstable,
    /// A term is not finite or does not fit in 8.24.
    OutOfRange,
};

/// The five 8.24 words of one stage. They only exist for a stable filter
/// whose terms fit in 8.24, or for the stage that lets the signal through.
// uses-cert: stamp GOLD 2BBF-2719-8100-C877
class BiquadCoeffs {
public:
    /// The pass-through stage.
    BiquadCoeffs();

    /// b0 = 1 and every other term 0: what an unused stage holds.
    // uses-cert: stamp GOLD DD94-1E33-C13F-A60E
    [[nodiscard]] static BiquadCoeffs passThrough() { return {}; }

    /// The words of the filter, or why it cannot run.
    [[nodiscard]] static std::expected<BiquadCoeffs, CoeffError> make(
        const Biquad& filter);

    /// The words in the memory order of the cells of a stage.
    // uses-cert: stamp GOLD 2921-B6F9-F695-53F1
    [[nodiscard]] const EqWords& words() const { return words_; }

    /// Same words.
    [[nodiscard]] bool operator==(const BiquadCoeffs&) const noexcept =
        default;

private:
    // uses-cert: stamp GOLD DCB6-69B1-0B92-1797
    explicit BiquadCoeffs(const EqWords& words) : words_(words) {}

    EqWords words_{};
};

}  // namespace dsp
