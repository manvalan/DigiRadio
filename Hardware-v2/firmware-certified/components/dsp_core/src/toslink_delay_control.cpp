// uses-cert: stamp-file GOLD D446-0AC5-2B02-DFF9
/// @file
/// Delay of the TOSLINK output.

#include "dsp/toslink_delay_control.hpp"

#include "dsp/path_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 8F8F-270E-3A98-29A4
std::expected<void, DspError> ToslinkDelayControl::set(ToslinkDelay delay)
{
    return silent_.run([this, delay] {
        const StereoCells cells{addressOf(v6::kCellToslinkDelayLeft),
            addressOf(v6::kCellToslinkDelayRight)};
        return writer_.writeStereo(cells, delay.samples());
    });
}

}  // namespace dsp
