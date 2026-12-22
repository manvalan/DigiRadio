// uses-cert: stamp-file GOLD 74A7-F689-1EEF-8729
/// @file
/// L5: the S/PDIF transmitter.

#include "atest/lines.hpp"
#include "atest/verdict.hpp"

namespace atest {

// uses-cert: stamp GOLD 01D8-D4D8-94A7-1FC7
LineResult runToslinkLine(const AudioTestPorts& ports)
{
    const auto state = ports.bench.dsp.checkSpdif(kProbeTimeout);
    if (!state) {
        return dspResult(state.error());
    }
    if (*state != dsp::SpdifState::AsProgrammed) {
        return LineFail{FailReason::RegisterMismatch};
    }
    return LinePass{};
}

}  // namespace atest
