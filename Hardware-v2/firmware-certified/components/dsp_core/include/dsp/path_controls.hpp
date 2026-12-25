// uses-cert: stamp-file GOLD 8ACE-E7B4-931F-FBC0
/// @file
/// Carries out the path commands on the running program.
#pragma once

#include <expected>
#include <optional>

#include "dsp/audio_controls.hpp"
#include "dsp/listening_desk.hpp"
#include "dsp/mixer_chip_state.hpp"
#include "dsp/path_command.hpp"
#include "dsp/safeload_writer.hpp"
#include "dsp/silent_section.hpp"

namespace dsp {

/// Owner of the signal paths and outputs. With the core stopped a command
/// gives CoreNotRunning and writes nothing.
// uses-cert: stamp GOLD 589B-EFFA-8836-064D
class PathControls {
public:
    /// The ports, the audio controls and the desk must outlive this object.
    // uses-cert: stamp GOLD DF12-F8C6-731E-B0B6
    PathControls(AudioPorts ports, AudioControls& controls,
                 ListeningDesk& desk) noexcept
        : desk_(desk),
          probe_(ports.probe),
          bus_(ports.bus),
          writer_(ports.bus, ports.delay),
          silent_(writer_, ports.delay, controls) {}

    /// Carries out one change.
    std::expected<void, DspError> run(const PathCommand& command);

    /// Takes the stored delay of the optical output; writes nothing.
    // uses-cert: stamp GOLD E572-B3DD-1388-948F
    void seed(ToslinkDelay delay) noexcept { kept_ = Kept{delay, true}; }

    /// Call when the program is lost: the delay is to be written again.
    void forget() noexcept;

    /// Writes the delay last wanted if the program may have lost it. After a
    /// failure it is tried again by the next call.
    std::expected<void, DspError> reapply();

    /// The levels of the inputs and the output mute the chip holds;
    /// CoreNotRunning with the core stopped. It writes nothing.
    [[nodiscard]] std::expected<MixerChipState, DspError> mixerChipState()
        const;

private:
    /// The delay wanted, and whether the program may not hold it.
    // uses-cert: stamp GOLD EC47-E7EF-E1A6-C982
    struct Kept {
        ToslinkDelay delay;
        bool stale;
    };

    /// Keeps the scene of the desk in step with the mute written.
    void noteSpeakerMute(MuteState state);
    std::expected<void, DspError> apply(const SetOutputMute& wanted);
    std::expected<void, DspError> apply(const SetSourceTrim& wanted);
    std::expected<void, DspError> apply(const SetDucking& wanted);
    std::expected<void, DspError> apply(const SelectTestSignal& wanted);
    std::expected<void, DspError> apply(const SetToslinkDelay& wanted);

    ListeningDesk& desk_;
    const ICoreProbe& probe_;
    IAdauBus& bus_;
    SafeloadWriter writer_;
    SilentSection silent_;
    std::optional<Kept> kept_{};
};

}  // namespace dsp
