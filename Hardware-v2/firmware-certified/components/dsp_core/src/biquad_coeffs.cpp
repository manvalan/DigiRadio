// uses-cert: stamp-file GOLD 4266-BE7B-BECC-91BC
/// @file
/// The words of one stage that is safe to run.

#include "dsp/biquad_coeffs.hpp"

#include <cmath>

#include "dsp/correction_constants.hpp"
#include "dsp/dsp_constants.hpp"

namespace dsp {

namespace {

/// The triangle test with room to spare. The feedback being added, both
/// poles are inside the unit circle when |a2| < 1 and |a1| < 1 - a2.
// uses-cert: stamp GOLD D041-F4B2-6C26-E4D0
bool polesWellInside(const Biquad& filter)
{
    return std::abs(filter.a2) < 1 - kPoleMargin &&
           std::abs(filter.a1) < 1 - filter.a2 - kPoleMargin;
}

}  // namespace

// uses-cert: stamp GOLD 1BE9-4DB2-BD38-508A
BiquadCoeffs::BiquadCoeffs() { words_[kEqSlotB0] = 1 << kFixedFractionBits; }

// uses-cert: stamp GOLD 1406-2A34-AD63-EE58
std::expected<BiquadCoeffs, CoeffError> BiquadCoeffs::make(
    const Biquad& filter)
{
    // The conversion first: it tells a term that is not a number apart from
    // a pole that is out.
    const auto words = eqWords(filter);
    if (!words && words.error() == DspError::BadArgument) {
        return std::unexpected(CoeffError::OutOfRange);
    }
    if (!words || !polesWellInside(filter)) {
        return std::unexpected(CoeffError::Unstable);
    }
    return BiquadCoeffs(*words);
}

}  // namespace dsp
