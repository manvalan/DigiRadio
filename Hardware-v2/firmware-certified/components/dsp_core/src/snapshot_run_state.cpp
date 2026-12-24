// uses-cert: stamp-file GOLD 99AD-D2A6-6168-C871
/// @file
/// Run state answered from the published status.

#include "dsp/snapshot_run_state.hpp"

#include "dsp/dsp_service_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 0F06-0EA5-9E16-971C
bool SnapshotRunState::running() const
{
    const DspSnapshot status = snapshot_.latest();
    return origin_.origin() == ProgramOrigin::Firmware
        && power_.analogOn() && status.state == DspState::Running
        && status.core.seen == CoreSeen::Running
        && clock_.now().since(status.takenAt) < kSnapshotStale;
}

}  // namespace dsp
