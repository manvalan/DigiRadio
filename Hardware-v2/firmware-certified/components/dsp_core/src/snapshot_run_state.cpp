// uses-cert: stamp-file GOLD 1CF5-D878-740F-1D16
/// @file
/// Run state answered from the published status.

#include "dsp/snapshot_run_state.hpp"

#include "dsp/dsp_service_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 5551-68ED-AEB2-B1A7
bool SnapshotRunState::running() const
{
    const DspSnapshot status = snapshot_.latest();
    return power_.analogOn() && status.state == DspState::Running
        && status.core.seen == CoreSeen::Running
        && clock_.now().since(status.takenAt) < kSnapshotStale;
}

}  // namespace dsp
