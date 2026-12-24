// uses-cert: stamp-file GOLD F882-6FBF-A3B5-972F
/// @file
/// The steps of a trim.

#include "dsp/trim_glide.hpp"

#include <cmath>

#include "dsp/trim_glide_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD DCF3-D934-EBF8-7D06
void TrimGlide::assume(TrimGain held)
{
    held_.gain = held;
    target_ = held;
}

// uses-cert: stamp GOLD EDA4-1C80-A4DF-8385
std::expected<void, DspError> TrimGlide::step()
{
    if (idle() || ports_.gate.permit() == TrimPermit::Wait) {
        return {};
    }
    const auto written = next().and_then(
        [this](TrimGain gain) { return write(gain); });
    if (!written) {
        target_ = held_.gain;
    }
    return written;
}

/// The gain one step closer to the target, or the target itself.
// uses-cert: stamp GOLD 0850-F250-ED5A-0593
std::expected<TrimGain, DspError> TrimGlide::next() const
{
    const double from = held_.gain.decibels();
    const double left = target_.decibels() - from;
    if (std::abs(left) <= kTrimGlideStepDb + kTrimGlideSlackDb) {
        return target_;
    }
    return TrimGain::make(from + std::copysign(kTrimGlideStepDb, left));
}

/// Writes the gain and, once written, holds it.
// uses-cert: stamp GOLD 73B8-79A1-10C1-BEEE
std::expected<void, DspError> TrimGlide::write(TrimGain gain)
{
    return ports_.trims.set({held_.input, gain}).transform(
        [this, gain] { held_.gain = gain; });
}

}  // namespace dsp
