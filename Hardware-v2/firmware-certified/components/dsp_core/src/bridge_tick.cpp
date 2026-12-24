// uses-cert: stamp-file GOLD D1BD-5502-5C62-8496
/// @file
/// The part of the bridge that runs in the DSP task.

#include "dsp/bridge_tick.hpp"

namespace dsp {

// uses-cert: stamp GOLD 982E-A5EE-8F69-AC1B
void BridgeTick::serveFor(std::chrono::milliseconds wait)
{
    const auto request = exchange_.take(wait);
    control_.supervise();
    if (request) {
        answer(*request);
    }
}

// uses-cert: stamp GOLD 6208-8BA4-2D47-532B
void BridgeTick::answer(const SigmaRequest& request)
{
    const BridgeStatusView status = control_.status();
    if (status.state != BridgeState::Connected || !status.scope) {
        exchange_.abandon(DspError::Timeout);
        return;
    }
    const auto outcome = core_.execute(request, *status.scope);
    if (outcome) {
        control_.activity();
    }
    const auto response = core_.response();
    exchange_.complete({outcome, {response.begin(), response.end()}});
}

}  // namespace dsp
