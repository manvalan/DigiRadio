// uses-cert: stamp-file GOLD 9F84-5AC8-2B00-DDA8
/// @file
/// Run state answered from the published status.

#include "dsp/snapshot_run_state.hpp"

#include "dsp/dsp_service_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD BABC-631D-33EB-7A21
bool SnapshotRunState::running() const
{
    const DspSnapshot status = snapshot_.latest();
    return origin_.origin() == ProgramOrigin::Firmware
        && power_.analogOn() && status.state == DspState::Running
        && status.core.seen == CoreSeen::Running
        && clock_.now().since(status.takenAt) < kSnapshotStale;
}

}  // namespace dsp
