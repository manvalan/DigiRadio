// uses-cert: stamp-file GOLD 7B4E-C285-95A8-914A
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
#include "dsp/path_controls.hpp"
#include "dsp/sound_controls.hpp"

namespace dsp {

/// What the tick uses. All of them must outlive it.
// uses-cert: stamp GOLD EB0C-5586-1159-A864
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
    /// Sound commands of the running program.
    SoundControls& sound;
    /// Path and output commands of the running program.
    PathControls& paths;
};

/// Runs in the task that owns the SPI bus, every kDspServicePeriod.
// uses-cert: stamp GOLD 7A89-2AC1-ADC9-3B09
class DspTaskTick {
public:
    /// Touches nothing until the first tick.
    // uses-cert: stamp GOLD 76B2-5C19-8135-9931
    explicit DspTaskTick(DspTaskPorts ports) noexcept : ports_(ports) {}

    /// Steps the service. In Running with the core seen running it carries
    /// out at most kCommandsPerTick commands; otherwise it refuses every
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
