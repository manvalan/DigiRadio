// uses-cert: stamp-file GOLD BE61-841D-4978-62E3
/// @file
/// The steps of a trim.

#include "dsp/trim_glide.hpp"

#include <cmath>

#include "dsp/trim_glide_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 9F53-327D-96D5-48CC
void TrimGlide::assume(TrimGain held)
{
    held_.gain = held;
    target_ = held;
}

// uses-cert: stamp GOLD 89D2-548B-313A-0F85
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
// uses-cert: stamp GOLD EEA5-0BD0-6689-5B60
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
// uses-cert: stamp GOLD 94FD-9AA1-B261-8A7C
std::expected<void, DspError> TrimGlide::write(TrimGain gain)
{
    return ports_.trims.set({held_.input, gain}).transform(
        [this, gain] { held_.gain = gain; });
}

}  // namespace dsp
