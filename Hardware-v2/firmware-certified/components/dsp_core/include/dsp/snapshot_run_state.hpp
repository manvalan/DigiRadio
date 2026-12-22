// uses-cert: stamp-file GOLD 188A-87CC-43AC-8F13
/// @file
/// Run state answered from the published status.
#pragma once

#include "dsp/analog_power.hpp"
#include "dsp/audio_snapshot.hpp"
#include "dsp/dsp_clock.hpp"
#include "dsp/run_state.hpp"

namespace dsp {

/// Any task may ask: it reads the last status of the DSP task and never the
/// bus.
// uses-cert: stamp GOLD 4BA3-4BD8-D7DA-5DC2
class SnapshotRunState final : public IDspRunState {
public:
    /// All of them must outlive the object.
    // uses-cert: stamp GOLD 2DBB-27CA-86E0-FBF3
    SnapshotRunState(const AudioSnapshot& snapshot, const IAnalogPower& power,
                     const IDspClock& clock) noexcept
        : snapshot_(snapshot), power_(power), clock_(clock) {}

    /// True only with the supply on and a status younger than
    /// kSnapshotStale that says Running with a core seen running.
    [[nodiscard]] bool running() const override;

private:
    const AudioSnapshot& snapshot_;
    const IAnalogPower& power_;
    const IDspClock& clock_;
};

}  // namespace dsp
