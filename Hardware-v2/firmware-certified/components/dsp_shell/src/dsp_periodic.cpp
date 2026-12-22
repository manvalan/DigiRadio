// uses-cert: stamp-file GOLD 71D2-6E73-5185-110C
/// @file
/// One period of the DSP task.

#include "dsp_shell/dsp_periodic.hpp"

namespace dsp_shell {

// uses-cert: stamp GOLD 2AB7-9B6A-E769-97A3
void DspPeriodic::tick(core::Instant<core::ms> /*now*/)
{
    work_.tick();
}

}  // namespace dsp_shell
