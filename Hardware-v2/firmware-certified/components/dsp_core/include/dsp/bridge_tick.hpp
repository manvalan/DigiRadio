// uses-cert: stamp-file GOLD 11DD-9383-83D8-B260
/// @file
/// The part of the bridge that runs in the DSP task.
#pragma once

#include <chrono>

#include "dsp/bridge_controller.hpp"
#include "dsp/bridge_exchange.hpp"
#include "dsp/sigma_bridge_core.hpp"

namespace dsp {

/// The only place where a bridge request reaches the bus, so it belongs to
/// the task that owns the bus. Call it between two ticks of the DSP task.
// uses-cert: stamp GOLD DC9C-1323-5517-1A7E
class BridgeTick {
public:
    /// Everything must outlive this object.
    // uses-cert: stamp GOLD F679-227A-E33E-0574
    BridgeTick(BridgeController& control, BridgeExchange& exchange,
        SigmaBridgeCore& core) noexcept
        : control_(control), exchange_(exchange), core_(core) {}

    /// Waits at most this long for a request, checks that the bridge may
    /// stay open and carries the request out in its scope. A request of a
    /// client no longer connected is refused without a transfer.
    void serveFor(std::chrono::milliseconds wait);

private:
    void answer(const SigmaRequest& request);

    BridgeController& control_;
    BridgeExchange& exchange_;
    SigmaBridgeCore& core_;
};

}  // namespace dsp
