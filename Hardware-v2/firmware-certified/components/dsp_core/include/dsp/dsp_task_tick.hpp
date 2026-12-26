// uses-cert: stamp-file GOLD 7C87-3008-2D27-FE2D
/// @file
/// One period of the DSP task: the service step, the mailbox and the
/// published status.
#pragma once

#include <expected>
#include <optional>

#include "dsp/audio_controls.hpp"
#include "dsp/audio_mailbox.hpp"
#include "dsp/bridge_ports.hpp"
#include "dsp/command_clock.hpp"
#include "dsp/sound_hold.hpp"
#include "dsp/audio_snapshot.hpp"
#include "dsp/dsp_clock.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/dsp_service.hpp"
#include "dsp/feature_applier.hpp"
#include "dsp/listening_desk.hpp"
#include "dsp/meter_sweeper.hpp"
#include "dsp/mixer_chip_state.hpp"
#include "dsp/path_controls.hpp"
#include "dsp/scene_desk.hpp"
#include "dsp/sound_controls.hpp"
#include "dsp/toslink_power.hpp"
#include "dsp/program_origin.hpp"
#include "dsp/u14_ports.hpp"

namespace dsp {

/// What acts on the sound of the running program. All of them must outlive
/// the tick.
// uses-cert: stamp GOLD 88BE-41EF-7895-F8D8
struct SoundPorts {
    /// Enhancement and dynamics commands.
    SoundControls& sound;
    /// Path and output commands.
    PathControls& paths;
    /// The wanted equalizer, over the same service.
    FeatureApplier& features;
    /// Mixer, equalizer and outputs, and the source listened.
    mixer::SceneDesk& scenes;
    /// The optical output, to tell what it is known to be; may be absent.
    const mixer::ToslinkPower* optical = nullptr;
};

/// What else changes or restricts what goes to the chip. All must outlive
/// the tick.
// uses-cert: stamp GOLD 85BF-5CC2-9BAC-E473
struct ChipSharers {
    /// Whether the cells of the firmware's program are on the chip.
    const IProgramOrigin& origin;
    /// Long work that may borrow the chip, stepped after the service.
    IDspJob& job;
    /// Why the sound may not be opened; the tick holds Ota and DspDownload.
    SoundHold& hold;
    /// Whether a firmware image is being received.
    const IUpdateActivity& update;
};

/// What the tick uses. All of them must outlive it.
// uses-cert: stamp GOLD CA1E-421A-0A26-5A47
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
    /// The sound of the running program.
    SoundPorts sounds;
    /// Who else may change what is on the chip.
    ChipSharers sharers;
};

/// Runs in the task that owns the SPI bus, every kDspServicePeriod.
// uses-cert: stamp GOLD 6E0D-B05F-8D2C-94FB
class DspTaskTick {
public:
    /// Touches nothing until the first tick. The sweeper must outlive the
    /// tick.
    // uses-cert: stamp GOLD 2410-F378-D17B-B3BD
    DspTaskTick(DspTaskPorts ports, MeterSweeper& meters) noexcept
        : ports_(ports), meters_(meters) {}

    /// Steps the service and then the job. While the chip is lent, and until
    /// the program is back, it refuses every command with Busy. In Running
    /// with the core seen running it writes again the sound the chip may have
    /// lost and carries out at most kCommandsPerTick commands, keeping the
    /// longest time each kind took; otherwise it
    /// refuses every unanswered one without touching the bus: NotPowered in
    /// AnalogOff, Unhealthy else. A foreign program refuses them too, with
    /// ForeignProgram: no cell is read or written. The status is published
    /// before any command is answered, so a waiter reads what its command
    /// left. The meters are swept, when due, only in Running and not within
    /// kMeterQuietAfterCommand of a command or of a start. While the sound
    /// is held a command that opensSound is answered with the Held error of
    /// the reason: nothing of it reaches the bus but what closingPartOf it
    /// gives, which is carried out first.
    void tick();

private:
    void serveRunning();
    void serveOne();
    void refuseAll(DspState state);
    void readChip();
    void refuseForeign();
    void publish();
    void publishOptical(const PlayingSound& playing);
    void followChip(DspState state);
    void followUpdate();
    /// A command as the gate lets it through.
    // uses-cert: stamp GOLD C811-88D0-2807-80F4
    struct Gated {
        /// What to carry out: nothing, all of it or what of it closes.
        std::optional<AudioCommand> run;
        /// The answer of a command the held sound refuses.
        std::optional<DspError> refusal;
    };

    [[nodiscard]] Gated gated(AudioCommand command);

    DspTaskPorts ports_;
    MeterSweeper& meters_;
    std::expected<AudioSettings, DspError> audio_ =
        std::unexpected(DspError::NotPowered);
    std::expected<EnhancementLevels, DspError> enhancements_ =
        std::unexpected(DspError::NotPowered);
    std::optional<MixerChipState> mixer_{};
    CommandClock timing_{ports_.clock};
};

}  // namespace dsp
