// uses-cert: stamp-file GOLD 39A0-50D9-E1EC-85BD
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

// uses-cert: stamp GOLD 88D8-B0D2-87BD-CA8C
radio::IPropertyWrites* trialWrites(const TrialSlot&)
{
    return nullptr;
}

// uses-cert: stamp GOLD 20E3-0940-0BA7-661E
boot::IHttpListener& appListener(Board& board)
{
    return board.services.api.server;
}

}  // namespace firmware
