// uses-cert: stamp-file GOLD C08B-F9CC-3524-25D2
/// @file
/// Run state read from the core status register.

#include "dsp/dsp_run_state.hpp"

#include "dsp/dsp_constants.hpp"
#include "dsp/healthy_read.hpp"

namespace dsp {

// uses-cert: stamp GOLD EA41-E2AD-4D8C-51B7
bool DspRunState::running() const
{
    return verifyCoreRunning(registers_.read16(kRegCoreStatus)).has_value();
}

}  // namespace dsp
