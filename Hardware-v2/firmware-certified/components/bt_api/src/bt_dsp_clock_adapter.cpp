// uses-cert: stamp-file GOLD FAD5-FFAE-E91D-C5FA
/// @file
/// The audio clock of the module, as the run state of the DSP tells it.

#include "bt_api/bt_dsp_clock_adapter.hpp"

namespace bt_api {

// uses-cert: stamp GOLD 10EC-A887-2921-ED05
bt1058::DspClock BtDspClockAdapter::dspClock() const
{
    const bool runs = run_ != nullptr && run_->running();
    return runs ? bt1058::DspClock::Running : bt1058::DspClock::Absent;
}

}  // namespace bt_api
