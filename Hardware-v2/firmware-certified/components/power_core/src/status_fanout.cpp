// uses-cert: stamp-file GOLD CA3D-FFC1-7ACA-2398
/// @file
/// Passes the round on.

#include "power/status_fanout.hpp"

namespace power {

// uses-cert: stamp GOLD 068D-747A-9B39-4D51
void StatusFanout::onRound(
    const PowerStatus& status, const ChargeDecision& charge)
{
    first_.onRound(status, charge);
    second_.onRound(status, charge);
}

}  // namespace power
