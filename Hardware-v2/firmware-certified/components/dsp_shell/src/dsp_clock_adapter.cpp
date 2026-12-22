// uses-cert: stamp-file GOLD D228-4BEB-3A34-822E
/// @file
/// Change of the type of an instant.

#include "dsp_shell/dsp_clock_adapter.hpp"

namespace dsp_shell {

// uses-cert: stamp GOLD 0120-5989-338D-AFAE
dsp::BootInstant DspClockAdapter::now() const
{
    return dsp::BootInstant{core::toChrono(clock_.now().fromOrigin())};
}

}  // namespace dsp_shell
