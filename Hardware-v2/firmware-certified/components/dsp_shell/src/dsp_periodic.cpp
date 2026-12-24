// uses-cert: stamp-file GOLD 1A07-FDE2-EFAA-10A0
/// @file
/// One period of the DSP task.

#include "dsp_shell/dsp_periodic.hpp"

namespace dsp_shell {

// uses-cert: stamp GOLD C77B-CA5D-7C53-F85B
void DspPeriodic::tick(core::Instant<core::ms> /*now*/)
{
    work_.tick();
}

}  // namespace dsp_shell
