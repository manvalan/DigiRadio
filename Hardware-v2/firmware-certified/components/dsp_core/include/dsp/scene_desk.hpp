// uses-cert: stamp-file GOLD A471-894B-C804-584E
/// @file
/// Carries out the mixer, equalizer and output commands on the sound that
/// plays. It is the one owner of that sound.
#pragma once

#include <array>
#include <expected>
#include <optional>
#include <span>

#include "dsp/audio_settings.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/eq_bank_switch.hpp"
#include "dsp/feature_applier.hpp"
#include "dsp/listening_desk.hpp"
#include "dsp/mix_command.hpp"
#include "dsp/playing_sound.hpp"
#include "dsp/scene_playback.hpp"
#include "dsp/sound_seed.hpp"
#include "dsp/speaker_correction_writer.hpp"

namespace dsp::mixer {

/// What the desk of the scenes uses. All must outlive it.
// uses-cert: stamp GOLD CC6D-DDA4-B025-7146
struct SceneDeskPorts {
    /// Owner of the strips as last written.
    ListeningDesk& desk;
    /// Owner of the curve.
    FeatureApplier& features;
    /// The equalizer, for the boost of the curve heard.
    const EqBankSwitch& banks;
    /// Who writes the steps of a scene.
    scene::SceneWriters writers;
    /// Who writes the corrections of the outputs.
    SpeakerCorrectionWriter& corrections;
};

/// Belongs to the task that owns the bus.
// uses-cert: stamp GOLD 4E77-46C6-A029-FCA3
class SceneDesk {
public:
    /// The factory sound: the radio scene, no correction, optical off.
    explicit SceneDesk(const SceneDeskPorts& ports);

    /// Carries out one command. What was left part way by an earlier one is
    /// brought back first. A change of strips that fails is undone; see
    /// ScenePlayback. A change the rules refuse, or of the level of the
    /// speaker, which is the volume's, is BadArgument and writes nothing.
    [[nodiscard]] std::expected<void, DspError> run(const MixCommand& command);

    /// Changes the source listened; see ListeningDesk::listen.
    [[nodiscard]] std::expected<void, DspError> listen(SourceIndex source);

    /// The sound that plays.
    [[nodiscard]] PlayingSound playing() const;

    /// Takes the stored sound, before the task starts. Writes nothing. The
    /// input of the saved source is the one heard: it is open in the scene,
    /// and alone when the stored scene does not have it.
    void seed(const SoundSeed& sound);

    /// Call after each download: writes the sound held on the program, with
    /// no output opened by it and no input open that the sound has closed.
    /// The optical output waits closed for the next listen().
    [[nodiscard]] std::expected<void, DspError> restore();

private:
    /// A scene applied by name.
    // uses-cert: stamp GOLD 6CC4-62BA-BBB7-8539
    struct Named {
        SceneId id;
        MixScene strips;
    };

    std::expected<void, DspError> apply(const EditScene& wanted);
    std::expected<void, DspError> apply(const RecallScene& wanted);
    std::expected<void, DspError> apply(const ShapeEq& wanted);
    std::expected<void, DspError> apply(const LoadCorrection& wanted);
    std::expected<void, DspError> write(const MixScene& wanted);
    void relight();

    SceneDeskPorts ports_;
    scene::ScenePlayback playback_;
    std::optional<Named> named_;
    OutputPower optical_ = OutputPower::Off;
    Corrections corrections_;
    /// The mute of the optical output, while it waits to be switched on.
    std::optional<MuteState> waiting_;
    SourceIndex source_ = SourceIndex::Radio;
};

}  // namespace dsp::mixer
