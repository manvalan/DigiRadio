// uses-cert: stamp-file GOLD E991-BAA7-37C8-2BEE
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
// uses-cert: stamp GOLD 193B-D357-42BD-1834
class DspTaskTick {
public:
    /// Touches nothing until the first tick.
    // uses-cert: stamp GOLD 76B2-5C19-8135-9931
    explicit DspTaskTick(DspTaskPorts ports) noexcept : ports_(ports) {}

    /// Steps the service. In Running it carries out at most
    /// kCommandsPerTick commands; otherwise it refuses every waiting one
    /// without touching the bus. The status is published before any command
    /// is answered, so a waiter reads what its command left.
    void tick();

private:
    void serveOne();
    void refuseAll(DspError cause);
    void publish();

    DspTaskPorts ports_;
    std::expected<AudioSettings, DspError> audio_ =
        std::unexpected(DspError::NotPowered);
};

}  // namespace dsp
