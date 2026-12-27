// uses-cert: stamp-file GOLD 7F43-D3A6-F225-EB6C
/// @file
/// The release: no trial routes and no writes of single properties.

#include "trial_wiring.hpp"
#include "wiring.hpp"

namespace firmware {

namespace {

/// A release owns nothing of the trial.
// uses-cert: stamp GOLD AC0C-3038-FD56-475E
void keepNothing(TrialSide*) {}

}  // namespace

// uses-cert: stamp GOLD AF2A-23FB-E1D4-4557
TrialSlot makeTrialSlot()
{
    return TrialSlot(nullptr, &keepNothing);
}

// uses-cert: stamp GOLD C4E2-4C88-5C11-D990
radio_shell::RadioTrialPorts trialPorts(const TrialSlot&)
{
    return {};
}

// uses-cert: stamp GOLD 20E3-0940-0BA7-661E
boot::IHttpListener& appListener(Board& board)
{
    return board.services.api.server;
}

}  // namespace firmware
