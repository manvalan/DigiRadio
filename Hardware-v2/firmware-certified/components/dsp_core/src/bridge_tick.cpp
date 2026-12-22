// uses-cert: stamp-file GOLD 37D1-901A-9E34-2EE2
/// @file
/// The part of the bridge that runs in the DSP task.

#include "dsp/bridge_tick.hpp"

namespace dsp {

// uses-cert: stamp GOLD D751-548F-B821-D971
void BridgeTick::serveFor(std::chrono::milliseconds wait)
{
    const auto request = exchange_.take(wait);
    control_.supervise();
    if (request) {
        answer(*request);
    }
}

// uses-cert: stamp GOLD 91F0-F374-1252-EC9F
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
