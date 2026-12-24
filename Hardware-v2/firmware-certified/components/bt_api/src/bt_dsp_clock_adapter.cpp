// uses-cert: stamp-file GOLD 9713-89B0-8993-10AE
/// @file
/// The audio clock of the module, as the run state of the DSP tells it.

#include "bt_api/bt_dsp_clock_adapter.hpp"

namespace bt_api {

// uses-cert: stamp GOLD B447-601A-68EC-597C
bt1058::DspClock BtDspClockAdapter::dspClock() const
{
    const bool runs = run_ != nullptr && run_->running();
    return runs ? bt1058::DspClock::Running : bt1058::DspClock::Absent;
}

}  // namespace bt_api
