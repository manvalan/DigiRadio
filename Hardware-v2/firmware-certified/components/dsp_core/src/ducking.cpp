// uses-cert: stamp-file GOLD DEE9-699D-0DE3-3ADB
/// @file
/// Lowering of the programme under the beep.

#include "dsp/ducking.hpp"

#include "dsp/fixed_point.hpp"
#include "dsp/path_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 5562-D36E-894C-7151
std::expected<void, DspError> Ducking::set(const SetDucking& wanted)
{
    const double decibels =
        wanted.state == DuckState::On ? wanted.depth.decibels() : 0;
    const StereoCells cells{
        addressOf(v6::kCellDuckLeft), addressOf(v6::kCellDuckRight)};
    return gainDbToFixed824(decibels).and_then(
        [this, &cells](std::int32_t word) {
            return writer_.writeStereo(cells, word);
        });
}

}  // namespace dsp
