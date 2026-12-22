// uses-cert: stamp-file GOLD 118A-BDE1-59DC-0CF9
/// @file
/// Lowering of the programme under the beep.

#include "dsp/ducking.hpp"

#include "dsp/fixed_point.hpp"
#include "dsp/path_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD A83A-3DF6-389E-C700
std::expected<void, DspError> Ducking::set(const SetDucking& wanted)
{
    const double decibels =
        wanted.state == DuckState::On ? wanted.depth.decibels() : 0;
    const StereoCells cells{
        addressOf(kCellDuckLeft), addressOf(kCellDuckRight)};
    return gainDbToFixed824(decibels).and_then(
        [this, &cells](std::int32_t word) {
            return writer_.writeStereo(cells, word);
        });
}

}  // namespace dsp
