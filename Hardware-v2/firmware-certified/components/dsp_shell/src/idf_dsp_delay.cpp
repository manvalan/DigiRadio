// uses-cert: stamp-file GOLD 8816-BE45-B071-A989
/// @file
/// Choice between spinning and sleeping.

#include "dsp_shell/idf_dsp_delay.hpp"

#include <chrono>

#include "dsp_shell/dsp_task_constants.hpp"

namespace dsp_shell {

// uses-cert: stamp GOLD 6DE9-537F-3A22-F050
void IdfDspDelay::waitMs(std::uint32_t milliseconds)
{
    wait(core::convertTo<core::us>(core::Delay<core::ms>{milliseconds}));
}

// uses-cert: stamp GOLD 91B0-12E5-0139-F1E5
void IdfDspDelay::wait(core::Delay<core::us> time)
{
    if (time < core::convertTo<core::us>(kBusyWaitBelow)) {
        busy_.spin(time);
        return;
    }
    // Up to the next millisecond first: the sleep must not be shorter.
    const auto whole =
        std::chrono::ceil<std::chrono::milliseconds>(core::toChrono(time));
    sleep_.wait(core::fromChrono<core::ms>(whole));
}

}  // namespace dsp_shell
