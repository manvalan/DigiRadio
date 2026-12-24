// uses-cert: stamp-file GOLD 85EA-63D5-187E-5D3F
/// @file
/// Lowering of the programme under the beep.

#include "dsp/ducking.hpp"

#include "dsp/fixed_point.hpp"
#include "dsp/path_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 8EAC-BA47-316B-536B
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
