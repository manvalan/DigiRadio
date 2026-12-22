// uses-cert: stamp-file GOLD B07A-047F-7EEA-9E01
/// @file
/// One period of the DSP task: the service step, the mailbox and the
/// published status.
#pragma once

#include <expected>

#include "dsp/audio_controls.hpp"
#include "dsp/audio_mailbox.hpp"
#include "dsp/audio_snapshot.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/dsp_service.hpp"

namespace dsp {

/// What the tick uses. All of them must outlive it.
// uses-cert: stamp GOLD 1189-4254-C9F4-45B8
struct DspTaskPorts {
    /// Brings the chip up and tells where it stands.
    DspService& service;
    /// Commands on the running program, over the same service.
    AudioControls& controls;
    /// Commands of the other tasks.
    AudioMailbox& mailbox;
    /// Status for the other tasks.
    AudioSnapshot& snapshot;
};

/// Runs in the task that owns the SPI bus, every kDspServicePeriodMs.
// uses-cert: stamp GOLD DD98-CA11-E070-8A9A
class DspTaskTick {
public:
    /// Touches nothing until the first tick.
    // uses-cert: stamp GOLD 76B2-5C19-8135-9931
    explicit DspTaskTick(DspTaskPorts ports) noexcept : ports_(ports) {}

    /// Steps the service. In Running it carries out at most
    /// kCommandsPerTick commands; otherwise it refuses every unanswered one
    /// without touching the bus: NotPowered in AnalogOff, Unhealthy in any
    /// other state. The status is published before any command
    /// is answered, so a waiter reads what its command left.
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
