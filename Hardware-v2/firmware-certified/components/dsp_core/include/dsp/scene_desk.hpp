// uses-cert: stamp-file GOLD A215-7662-5E96-D834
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
#include "dsp/input_availability.hpp"
#include "dsp/listening_desk.hpp"
#include "dsp/mix_command.hpp"
#include "dsp/playing_sound.hpp"
#include "dsp/scene_playback.hpp"
#include "dsp/sound_seed.hpp"
#include "dsp/speaker_correction_writer.hpp"

namespace dsp::mixer {

/// What the desk of the scenes uses. All must outlive it.
// uses-cert: stamp GOLD 92FB-6D93-85A7-FB74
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
    /// Which inputs a command may open.
    const IInputAvailability& inputs;
};

/// Belongs to the task that owns the bus.
// uses-cert: stamp GOLD E5C2-EDC1-FF51-3280
class SceneDesk {
public:
    /// The factory sound: the radio scene, no correction, optical off.
    explicit SceneDesk(const SceneDeskPorts& ports);

    /// Carries out one command. What was left part way by an earlier one is
    /// brought back first. A change of strips that fails is undone; see
    /// ScenePlayback. A change the rules refuse, or of the level of the
    /// speaker, which is the volume's, is BadArgument and writes nothing.
    /// So is a scene, edited or recalled, that the inputs do not admit.
    [[nodiscard]] std::expected<void, DspError> run(const MixCommand& command);

    /// Changes the source listened; see ListeningDesk::listen. A waiting
    /// optical output is due again, for retryOptical.
    [[nodiscard]] std::expected<void, DspError> listen(SourceIndex source);

    /// The sound that plays.
    [[nodiscard]] PlayingSound playing() const;

    /// Takes the stored sound, before the task starts. Writes nothing. The
    /// input of the saved source is the one heard: it is open in the scene,
    /// and alone when the stored scene does not have it. A stored input that
    /// the inputs do not admit stays closed; see PlayingSound::withheld.
    void seed(const SoundSeed& sound);

    /// Call after each download: writes the sound held on the program, with
    /// no input open that the sound has closed. It never switches the
    /// optical output on: a wanted one waits closed for retryOptical.
    [[nodiscard]] std::expected<void, DspError> restore();

    /// The analog section is off: no output is open until a source is
    /// listened again.
    // uses-cert: stamp GOLD 232C-BC73-A3CA-3A97
    void outputsClosed() noexcept { optical_.open = false; }

    /// The only way the stored wish switches the optical output on: the
    /// waiting one, if a try is due and a source was listened since the
    /// outputs were closed. A try is due after a download, after a source
    /// change and after a refusal that may have passed. The caller asks
    /// only on a running program while nothing holds the sound.
    void retryOptical();

private:
    /// The optical output as wanted and as waiting.
    // uses-cert: stamp GOLD EAEC-C1FB-11F4-0049
    struct Optical {
        /// What the listener wants, whatever the transmitter answered.
        OutputPower wanted = OutputPower::Off;
        /// Its mute, while it waits to be switched on.
        std::optional<MuteState> waiting;
        /// A source was listened since the outputs were closed.
        bool open = false;
        /// The last try to switch it on was refused.
        bool refused = false;
        /// A try to switch it on is owed to the next tick.
        bool due = false;
    };

    /// A scene applied by name.
    // uses-cert: stamp GOLD 6CC4-62BA-BBB7-8539
    struct Named {
        SceneId id;
        MixScene strips;
    };

    /// Where the strips come from.
    // uses-cert: stamp GOLD B514-267D-82EA-CA3A
    struct Origin {
        /// The scene last applied by name.
        std::optional<Named> named;
        /// What the start kept closed.
        std::optional<WithheldInput> withheld;
    };

    std::expected<void, DspError> apply(const EditScene& wanted);
    std::expected<void, DspError> apply(const RecallScene& wanted);
    std::expected<void, DspError> write(const MixScene& wanted);
    void relight();

    SceneDeskPorts ports_;
    scene::ScenePlayback playback_;
    Origin origin_;
    Optical optical_;
    Corrections corrections_;
    SourceIndex source_ = SourceIndex::Radio;
};

}  // namespace dsp::mixer
