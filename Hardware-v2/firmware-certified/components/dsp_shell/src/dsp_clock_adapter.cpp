// uses-cert: stamp-file GOLD ECF5-405B-AA72-BF21
/// @file
/// Change of the type of an instant.

#include "dsp_shell/dsp_clock_adapter.hpp"

namespace dsp_shell {

// uses-cert: stamp GOLD 1EB7-1F69-F32C-63C4
dsp::BootInstant DspClockAdapter::now() const
{
    return dsp::BootInstant{core::toChrono(clock_.now().fromOrigin())};
}

}  // namespace dsp_shell
