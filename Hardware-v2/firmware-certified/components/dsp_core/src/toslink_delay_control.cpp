// uses-cert: stamp-file GOLD 0180-1A54-51D4-06DD
/// @file
/// Delay of the TOSLINK output.

#include "dsp/toslink_delay_control.hpp"

#include "dsp/path_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD E8DC-4BBC-A24D-6B57
std::expected<void, DspError> ToslinkDelayControl::set(ToslinkDelay delay)
{
    return silent_.run([this, delay] {
        const StereoCells cells{addressOf(kCellToslinkDelayLeft),
            addressOf(kCellToslinkDelayRight)};
        return writer_.writeStereo(cells, delay.samples());
    });
}

}  // namespace dsp
