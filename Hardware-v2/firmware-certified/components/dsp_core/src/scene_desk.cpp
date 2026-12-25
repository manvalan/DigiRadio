// uses-cert: stamp-file GOLD EA54-1439-316F-C157
/// @file
/// The commands on the sound that plays.

#include "dsp/scene_desk.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstddef>
#include <variant>

#include "dsp/factory_scenes.hpp"
#include "dsp/scene_apply.hpp"
#include "dsp/scene_rules.hpp"
#include "dsp/scene_transition.hpp"
#include "dsp/strip_writer_constants.hpp"

namespace dsp::mixer {

namespace {

using Done = std::expected<void, DspError>;

/// Where a change of strips goes, and by which steps.
// uses-cert: stamp GOLD CFBC-50E3-4AEC-74F8
struct Move {
    const MixScene& target;
    std::span<const scene::SceneStep> steps;
};

/// Whether the change moves the level of the speaker.
// uses-cert: stamp GOLD F62D-D12A-DB7B-235C
bool movesVolume(const scene::SceneChange& change)
{
    const auto* level = std::get_if<scene::SetOutputLevel>(&change);
    return level != nullptr && level->output == MixerOutput::BtSpeaker;
}

/// The last power a request asks of the optical output, if it asks one.
// uses-cert: stamp GOLD 4557-50CE-9C55-48D6
std::optional<OutputPower> powerAsked(
    std::span<const scene::SceneChange> changes)
{
    std::optional<OutputPower> asked;
    for (const scene::SceneChange& change : changes) {
        const auto* power = std::get_if<scene::SetOutputPower>(&change);
        if (power != nullptr && power->output == MixerOutput::Toslink) {
            asked = power->power;
        }
    }
    return asked;
}

/// `applied` over `current`, with the volume left to the speaker.
// uses-cert: stamp GOLD D8A2-0505-9AEF-AFAB
MixScene keepingVolume(const MixScene& current, const MixScene& applied)
{
    const MixScene over = scene::appliedOver(current, applied);
    OutputStrip speaker = over.output(MixerOutput::BtSpeaker);
    speaker.level = current.output(MixerOutput::BtSpeaker).level;
    return *over.withOutput(MixerOutput::BtSpeaker, speaker);
}

/// How the mute of an output is left; one with its power off stays muted.
// uses-cert: stamp GOLD 2E20-BFFE-7CC4-2068
MuteState heldFor(const OutputStrip& strip)
{
    return strip.power == OutputPower::Off ? MuteState::Muted : strip.mute;
}

/// Nothing left part way by a source change or by a scene.
// uses-cert: stamp GOLD 97BD-61B2-9BE6-8F87
Done readyOf(const SceneDeskPorts& ports, scene::ScenePlayback& playback)
{
    return ports.desk.settle().and_then(
        [&playback] { return playback.settle(); });
}

/// The curve's headroom follows the inputs that are open.
// uses-cert: stamp GOLD C90C-8156-74C1-9FFB
void followInputs(const SceneDeskPorts& ports)
{
    ports.features.room(ports.desk.scene().openInputs());
}

/// `scene` with the optical output as said; a closed one is also muted.
// uses-cert: stamp GOLD F8D8-ED78-483A-C6C2
MixScene withOptical(const MixScene& scene, OutputPower power)
{
    OutputStrip strip = scene.output(MixerOutput::Toslink);
    strip.power = power;
    if (power == OutputPower::Off) {
        strip.mute = MuteState::Muted;
    }
    return *scene.withOutput(MixerOutput::Toslink, strip);
}

/// The strips with a waiting optical output switched on.
// uses-cert: stamp GOLD 6BEA-BB58-36CF-52BF
MixScene withWaiting(
    const MixScene& scene, const std::optional<MuteState>& waiting)
{
    if (!waiting) {
        return scene;
    }
    OutputStrip strip = scene.output(MixerOutput::Toslink);
    strip.power = OutputPower::On;
    strip.mute = *waiting;
    return *scene.withOutput(MixerOutput::Toslink, strip);
}

/// `scene` with every input closed, its mutes kept.
// uses-cert: stamp GOLD 5ACE-5ED0-B32F-91EE
MixScene inputsClosed(MixScene scene)
{
    for (std::size_t at = 0; at < kMixerStripCount; ++at) {
        const auto input = static_cast<MixerInput>(at);
        InputStrip strip = scene.input(input);
        strip.level = kClosedChannel;
        scene = scene.withInput(input, strip);
    }
    return scene;
}

/// The stored scene with the saved source heard: as stored when its input
/// is open in it, else that input alone at the level it was given.
// uses-cert: stamp GOLD 74B7-111E-0362-182C
MixScene heardThrough(const ListeningDesk& desk, const SoundSeed& sound)
{
    const MixerInput input = inputOf(sound.source);
    if (!isClosed(sound.scene.input(input).level)) {
        return sound.scene;
    }
    const TrimGain given =
        desk.levels().at(static_cast<std::size_t>(input));
    const core::Level<core::ddB> tenths{static_cast<std::int32_t>(
        std::lround(given.decibels() * kTenthsPerDecibel))};
    return inputsClosed(sound.scene).withInput(
        input, {*ChannelGain::make(tenths), MuteState::Passing});
}

/// A new program holds flat stages: only the others are written.
// uses-cert: stamp GOLD 6228-7282-B6A9-E7E4
Done loadChanged(const SceneDeskPorts& ports, const Corrections& kept)
{
    for (const SpeakerCorrection& words : kept) {
        if (words == SpeakerCorrection::flat(words.output())) {
            continue;
        }
        const MuteState held =
            heldFor(ports.desk.scene().output(words.output()));
        if (const Done done = ports.corrections.load(words, held); !done) {
            return done;
        }
    }
    return {};
}

/// Plays the steps to the target, which the desk then holds.
// uses-cert: stamp GOLD EE9E-2457-2787-C513
Done moveTo(const SceneDeskPorts& ports, scene::ScenePlayback& playback,
    const Move& move)
{
    const Done done = playback.play(
        {ports.desk.scene(), move.steps, ports.banks.soundingBoost()});
    if (done) {
        ports.desk.adopt(move.target);
        followInputs(ports);
    }
    return done;
}

}  // namespace

// uses-cert: stamp GOLD 2952-916E-802C-1513
SceneDesk::SceneDesk(const SceneDeskPorts& ports)
    : ports_(ports),
      playback_(ports.writers),
      named_(Named{FactoryScene::Radio, ports.desk.scene()}),
      corrections_{SpeakerCorrection::flat(MixerOutput::BtSpeaker),
                   SpeakerCorrection::flat(MixerOutput::Toslink),
                   SpeakerCorrection::flat(MixerOutput::Esp32)}
{
}

// uses-cert: stamp GOLD 601C-26B5-A448-7E7A
std::expected<void, DspError> SceneDesk::run(const MixCommand& command)
{
    return readyOf(ports_, playback_).and_then([this, &command] {
        return std::visit(
            [this](const auto& wanted) { return apply(wanted); }, command);
    });
}

// uses-cert: stamp GOLD AB8B-192A-1020-0390
std::expected<void, DspError> SceneDesk::listen(SourceIndex source)
{
    return playback_.settle().and_then([this, source] {
        const Done done = ports_.desk.listen(source);
        if (done && source != SourceIndex::Beep) {
            source_ = source;
            relight();
        }
        followInputs(ports_);
        return done;
    });
}

// uses-cert: stamp GOLD CC8F-AF96-83A0-71A5
PlayingSound SceneDesk::playing() const
{
    const MixScene strips = ports_.desk.scene();
    const bool kept =
        named_ && named_->strips == withWaiting(strips, waiting_);
    return {strips,
            kept ? std::optional{named_->id} : std::nullopt,
            ports_.desk.listened(), ports_.features.curve(),
            ports_.features.preset(), optical_};
}

// uses-cert: stamp GOLD 7EC2-CF51-5FCA-1A0B
void SceneDesk::seed(const SoundSeed& sound)
{
    ports_.desk.adopt(sound.scene);
    const MixScene strips =
        withOptical(heardThrough(ports_.desk, sound), sound.optical);
    ports_.desk.adopt(strips);
    ports_.features.seed(sound.curve, sound.preset);
    if (sound.named) {
        named_ = Named{*sound.named, strips};
    }
    optical_ = sound.optical;
    corrections_ = sound.corrections;
    source_ = sound.source;
}

// uses-cert: stamp GOLD 7B42-ED09-165E-120F
std::expected<void, DspError> SceneDesk::restore()
{
    const MixScene wanted = ports_.desk.scene();
    if (optical_ == OutputPower::On && !waiting_) {
        waiting_ = wanted.output(MixerOutput::Toslink).mute;
    }
    ports_.desk.downloaded();
    playback_.reset();
    const Done written = write(wanted);
    if (!written) {
        // Kept for the next download.
        ports_.desk.adopt(wanted);
        return written;
    }
    return loadChanged(ports_, corrections_);
}

/// The saved source first, so that the radio only ever closes; then the
/// strips, with the optical output closed.
// uses-cert: stamp GOLD 44B9-9E73-558B-8814
std::expected<void, DspError> SceneDesk::write(const MixScene& wanted)
{
    const Done crossed = source_ == SourceIndex::Radio
        ? Done{} : ports_.desk.listen(source_);
    return crossed.and_then([this, &wanted] {
        const MixScene target = withOptical(
            keepingVolume(ports_.desk.scene(), wanted), OutputPower::Off);
        const auto steps = scene::transition(
            ports_.desk.scene(), target, ports_.banks.soundingBoost());
        return moveTo(ports_, playback_, {target, steps});
    });
}

/// Switches the optical output that waited. One that may not be switched
/// on stays off and muted.
// uses-cert: stamp GOLD 4DCA-AA3C-F971-A4B7
void SceneDesk::relight()
{
    const OutputPower on = OutputPower::On;
    if (!waiting_ || !ports_.writers.power.set(MixerOutput::Toslink, on)) {
        return;
    }
    const MixScene target = withWaiting(ports_.desk.scene(), waiting_);
    const auto steps = scene::transition(
        ports_.desk.scene(), target, ports_.banks.soundingBoost());
    // A failure is undone by the playback; the output waits closed.
    if (moveTo(ports_, playback_, {target, steps})) {
        waiting_.reset();
    }
}

// uses-cert: stamp GOLD F0AC-820B-7FB5-51D5
std::expected<void, DspError> SceneDesk::apply(const EditScene& wanted)
{
    const std::span<const scene::SceneChange> changes = wanted.changes;
    const auto outcome = scene::SceneRules::apply(
        ports_.desk.scene(), changes, ports_.banks.soundingBoost());
    if (!outcome || std::ranges::any_of(changes, movesVolume)) {
        return std::unexpected(DspError::BadArgument);
    }
    return moveTo(ports_, playback_, {outcome->scene, outcome->steps})
        .transform([this, changes] {
            if (const auto asked = powerAsked(changes)) {
                optical_ = *asked;
                waiting_.reset();
            }
        });
}

// uses-cert: stamp GOLD 44EE-EF4F-B72C-F936
std::expected<void, DspError> SceneDesk::apply(const RecallScene& wanted)
{
    const MixScene target =
        keepingVolume(ports_.desk.scene(), wanted.scene);
    const auto steps = scene::transition(
        ports_.desk.scene(), target, ports_.banks.soundingBoost());
    const Done done = moveTo(ports_, playback_, {target, steps});
    return done.transform([this, &wanted, &target] {
        named_ = Named{wanted.id, target};
    });
}

// uses-cert: stamp GOLD D961-688D-D3A9-3E69
std::expected<void, DspError> SceneDesk::apply(const ShapeEq& wanted)
{
    followInputs(ports_);
    return ports_.features.shape(wanted.curve, wanted.preset);
}

/// A correction that fails is replaced again by the one before, so that the
/// output is not left with stages of two.
// uses-cert: stamp GOLD 3EA1-729D-483D-ECD3
std::expected<void, DspError> SceneDesk::apply(const LoadCorrection& wanted)
{
    const MixerOutput output = wanted.words.output();
    const MuteState held = heldFor(ports_.desk.scene().output(output));
    SpeakerCorrection& kept =
        corrections_.at(static_cast<std::size_t>(output));
    const Done done = ports_.corrections.load(wanted.words, held);
    if (!done) {
        static_cast<void>(ports_.corrections.load(kept, held));
        return done;
    }
    kept = wanted.words;
    return done;
}

}  // namespace dsp::mixer
