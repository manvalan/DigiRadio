// uses-cert: stamp-file GOLD 8446-5024-2EE8-E706
/// @file
/// Delay of the TOSLINK output.

#include "dsp/toslink_delay_control.hpp"

#include "dsp/path_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD C3E1-9A70-8CA8-FF5E
std::expected<void, DspError> ToslinkDelayControl::set(ToslinkDelay delay)
{
    return silent_.run([this, delay] {
        const StereoCells cells{addressOf(kCellToslinkDelayLeft),
            addressOf(kCellToslinkDelayRight)};
        return writer_.writeStereo(cells, delay.samples());
    });
}

}  // namespace dsp
