// uses-cert: stamp-file GOLD F3AC-3C9F-ECCB-2638
/// @file
/// One period of the DSP task: the service step, the mailbox and the
/// published status.
#pragma once

#include <expected>

#include "dsp/audio_controls.hpp"
#include "dsp/audio_mailbox.hpp"
#include "dsp/audio_snapshot.hpp"
#include "dsp/dsp_clock.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/dsp_service.hpp"
#include "dsp/feature_applier.hpp"

namespace dsp {

/// What the tick uses. All of them must outlive it.
// uses-cert: stamp GOLD B5BC-B93F-7CAF-003C
struct DspTaskPorts {
    /// Brings the chip up and tells where it stands.
    DspService& service;
    /// Commands on the running program, over the same service.
    AudioControls& controls;
    /// Commands of the other tasks.
    AudioMailbox& mailbox;
    /// Status for the other tasks.
    AudioSnapshot& snapshot;
    /// Time of each step and status.
    const IDspClock& clock;
    /// The wanted sound, over the same service.
    FeatureApplier& features;
};

/// Runs in the task that owns the SPI bus, every kDspServicePeriod.
// uses-cert: stamp GOLD 417F-964B-F31D-73BC
class DspTaskTick {
public:
    /// Touches nothing until the first tick.
    // uses-cert: stamp GOLD 76B2-5C19-8135-9931
    explicit DspTaskTick(DspTaskPorts ports) noexcept : ports_(ports) {}

    /// Steps the service. In Running with the core seen running it writes
    /// again the sound the chip may have lost and carries out at most
    /// kCommandsPerTick commands; otherwise it refuses every
    /// unanswered one without touching the bus: NotPowered in AnalogOff,
    /// Unhealthy else. The status is published before any command is
    /// answered, so a waiter reads what its command left.
    void tick();

private:
    void serveOne();
    void refuseAll(DspState state);
    void publish();

    DspTaskPorts ports_;
    std::expected<AudioSettings, DspError> audio_ =
        std::unexpected(DspError::NotPowered);
};

}  // namespace dsp
