// uses-cert: stamp-file GOLD 7795-191B-B6F5-8D94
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
// uses-cert: stamp GOLD BF97-2FB2-AF49-7D77
class SnapshotRunState final : public IDspRunState {
public:
    /// All of them must outlive the object.
    // uses-cert: stamp GOLD 4484-73BE-9C59-6466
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
