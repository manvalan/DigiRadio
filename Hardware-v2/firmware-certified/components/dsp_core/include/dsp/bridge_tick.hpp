// uses-cert: stamp-file GOLD 0C81-1D94-CABB-3E68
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
// uses-cert: stamp GOLD 804D-7B21-B0EE-58BE
class BridgeTick {
public:
    /// Everything must outlive this object.
    // uses-cert: stamp GOLD EFBC-539C-06C7-4383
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
