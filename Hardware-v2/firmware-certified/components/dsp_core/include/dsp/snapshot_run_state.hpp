// uses-cert: stamp-file GOLD 3EEC-5EF3-9A1D-8F30
/// @file
/// Run state answered from the published status.
#pragma once

#include "dsp/analog_power.hpp"
#include "dsp/audio_snapshot.hpp"
#include "dsp/dsp_clock.hpp"
#include "dsp/program_origin.hpp"
#include "dsp/run_state.hpp"

namespace dsp {

/// Any task may ask: it reads the last status of the DSP task and never the
/// bus.
// uses-cert: stamp GOLD 1188-E2A5-368D-7121
class SnapshotRunState final : public IDspRunState {
public:
    /// All of them must outlive the object.
    // uses-cert: stamp GOLD 5878-C3DE-D49B-281D
    SnapshotRunState(const AudioSnapshot& snapshot, const IAnalogPower& power,
                     const IDspClock& clock,
                     const IProgramOrigin& origin) noexcept
        : snapshot_(snapshot), power_(power), clock_(clock),
          origin_(origin) {}

    /// True only with the supply on and a status younger than
    /// kSnapshotStale that says Running with a core seen running,
    /// and only for the firmware's program.
    [[nodiscard]] bool running() const override;

private:
    const AudioSnapshot& snapshot_;
    const IAnalogPower& power_;
    const IDspClock& clock_;
    const IProgramOrigin& origin_;
};

}  // namespace dsp
