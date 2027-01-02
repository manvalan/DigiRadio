// uses-cert: stamp-file GOLD DDD5-4C0F-564A-CEAC
/// @file
/// The commands on the sound that plays.

#include "dsp/scene_desk.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstddef>
#include <type_traits>
#include <variant>

#include "dsp/factory_scenes.hpp"
#include "dsp/scene_apply.hpp"
#include "dsp/scene_rules.hpp"
#include "dsp/scene_transition.hpp"
#include "dsp/start_admission.hpp"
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

/// The last mute a request asks of the optical output, if it asks one.
// uses-cert: stamp GOLD 81DE-9355-A754-3503
std::optional<MuteState> muteAsked(
    std::span<const scene::SceneChange> changes)
{
    std::optional<MuteState> asked;
    for (const scene::SceneChange& change : changes) {
        const auto* mute = std::get_if<scene::SetOutputMute>(&change);
        if (mute != nullptr && mute->output == MixerOutput::Toslink) {
            asked = mute->mute;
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

/// Whether a refused switch of the transmitter may succeed by itself.
// uses-cert: stamp GOLD 4421-88AE-AD98-9321
bool mayPass(DspError cause)
{
    return cause == DspError::Busy || cause == DspError::NotPowered
        || cause == DspError::CoreNotRunning
        || cause >= DspError::HeldStopping;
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

/// `scene` with the optical output as said. A closed one keeps the mute of
/// its scene, which it gets back when it is switched on; the steps that
/// close it write the cells muted, and nothing opens an output that is off.
// uses-cert: stamp GOLD 5081-9B6A-01EB-0FB2
MixScene withOptical(const MixScene& scene, OutputPower power)
{
    OutputStrip strip = scene.output(MixerOutput::Toslink);
    strip.power = power;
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

/// `stored` with every input that may not be opened closed: the rule of a
/// recalled scene, applied to one with no input open.
// uses-cert: stamp GOLD 7AE0-AF0D-D9C7-CFE1
Admitted admittedOf(
    const MixScene& stored, const IInputAvailability& inputs)
{
    Admitted result{stored};
    const MixScene silent = inputsClosed(stored);
    auto admitted = scene::SceneRules::admits(silent, result.scene, inputs);
    while (!admitted && result.hearing == Hearing::SavedSource) {
        result = afterRefusal(result, admitted.error());
        admitted = scene::SceneRules::admits(silent, result.scene, inputs);
    }
    return result;
}

/// What the record keeps while the stored sound is held back.
// uses-cert: stamp GOLD D811-3464-2EA0-F1FE
std::optional<Withheld> withheldOf(
    const std::optional<StartHold>& hold, const SoundSeed& sound)
{
    if (!hold) {
        return std::nullopt;
    }
    const ActiveScene recorded = sound.named
        ? ActiveScene{*sound.named}
        : ActiveScene{CustomScene::of(sound.scene)};
    return Withheld{*hold, recorded};
}

/// What the desk starts from.
// uses-cert: stamp GOLD 6D4B-86E8-8E9A-FF8A
struct Start {
    MixScene strips;
    std::optional<Withheld> withheld;
};

/// The stored sound as it may start: what may not be used closed, the saved
/// source heard and the optical output as wished.
// uses-cert: stamp GOLD D157-3F6E-0D6B-CDBA
Start startOf(const SceneDeskPorts& ports, const SoundSeed& sound)
{
    // Keeps the level given to each input, also to a closed one.
    ports.desk.adopt(sound.scene);
    const Admitted admitted = admittedOf(sound.scene, ports.inputs);
    SoundSeed usable = sound;
    usable.scene = admitted.scene;
    const MixScene strips =
        startStrips(admitted, heardThrough(ports.desk, usable));
    return {withOptical(strips, sound.optical),
            withheldOf(admitted.withheld, sound)};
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

/// Writes a curve, with the headroom of the inputs that are open.
// uses-cert: stamp GOLD 3B8F-A0DA-85B3-A68A
Done shape(const SceneDeskPorts& ports, const ShapeEq& wanted)
{
    followInputs(ports);
    return ports.features.shape(wanted.curve, wanted.preset);
}

/// A correction that fails is replaced again by the one before, so that the
/// output is not left with stages of two.
// uses-cert: stamp GOLD 67F2-8581-D5C8-F237
Done correct(const SceneDeskPorts& ports, const LoadCorrection& wanted,
             Corrections& corrections)
{
    const MixerOutput output = wanted.words.output();
    const MuteState held = heldFor(ports.desk.scene().output(output));
    SpeakerCorrection& kept =
        corrections.at(static_cast<std::size_t>(output));
    const Done done = ports.corrections.load(wanted.words, held);
    if (!done) {
        static_cast<void>(ports.corrections.load(kept, held));
        return done;
    }
    kept = wanted.words;
    return done;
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

// uses-cert: stamp GOLD BEFD-FE24-CFAF-FC41
SceneDesk::SceneDesk(const SceneDeskPorts& ports)
    : ports_(ports),
      playback_(ports.writers),
      origin_{Named{FactoryScene::Radio, ports.desk.scene()}, std::nullopt},
      corrections_{SpeakerCorrection::flat(MixerOutput::BtSpeaker),
                   SpeakerCorrection::flat(MixerOutput::Toslink),
                   SpeakerCorrection::flat(MixerOutput::Esp32)}
{
}

// uses-cert: stamp GOLD 6CEA-C985-DBEB-C02D
std::expected<void, DspError> SceneDesk::run(const MixCommand& command)
{
    return readyOf(ports_, playback_).and_then([this, &command] {
        return std::visit(
            [this](const auto& wanted) {
                using Wanted = std::decay_t<decltype(wanted)>;
                if constexpr (std::is_same_v<Wanted, ShapeEq>) {
                    return shape(ports_, wanted);
                } else if constexpr (std::is_same_v<Wanted,
                                                    LoadCorrection>) {
                    return correct(ports_, wanted, corrections_);
                } else {
                    return apply(wanted);
                }
            },
            command);
    });
}

// uses-cert: stamp GOLD DE9A-E567-C374-55E6
std::expected<void, DspError> SceneDesk::listen(SourceIndex source)
{
    return playback_.settle().and_then([this, source] {
        const Done done = ports_.desk.listen(source);
        if (done && source != SourceIndex::Beep) {
            source_ = source;
            optical_.open = true;
            optical_.due = optical_.waiting.has_value();
        }
        followInputs(ports_);
        return done;
    });
}

// uses-cert: stamp GOLD 6089-84E5-C959-EBED
PlayingSound SceneDesk::playing() const
{
    const MixScene strips = ports_.desk.scene();
    const std::optional<Named>& named = origin_.named;
    const bool kept =
        named && named->strips == withWaiting(strips, optical_.waiting);
    return {strips,
            kept ? std::optional{named->id} : std::nullopt,
            ports_.desk.listened(), ports_.features.curve(),
            ports_.features.preset(), {optical_.wanted, optical_.refused},
            origin_.withheld};
}

// uses-cert: stamp GOLD 6D6F-4C2B-A6CB-81D4
void SceneDesk::seed(const SoundSeed& sound)
{
    const Start start = startOf(ports_, sound);
    ports_.desk.adopt(start.strips);
    ports_.features.seed(sound.curve, sound.preset);
    origin_.withheld = start.withheld;
    // With an input closed the strips are no longer those of any name.
    if (start.withheld) {
        origin_.named.reset();
    } else if (sound.named) {
        origin_.named = Named{*sound.named, start.strips};
    }
    optical_.wanted = sound.optical;
    corrections_ = sound.corrections;
    source_ = sound.source;
}

// uses-cert: stamp GOLD 08A6-6133-270A-E8F1
std::expected<void, DspError> SceneDesk::restore()
{
    const MixScene wanted = ports_.desk.scene();
    if (optical_.wanted == OutputPower::On && !optical_.waiting) {
        optical_.waiting = wanted.output(MixerOutput::Toslink).mute;
    }
    optical_.due = optical_.waiting.has_value();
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
// uses-cert: stamp GOLD 8994-D81A-1D22-73DC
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
// uses-cert: stamp GOLD 7602-7103-54FB-D9D2
void SceneDesk::relight()
{
    if (!optical_.waiting) {
        return;
    }
    const auto switched =
        ports_.writers.power.set(MixerOutput::Toslink, OutputPower::On);
    optical_.refused = !switched;
    optical_.due = !switched && mayPass(switched.error());
    if (!switched) {
        return;
    }
    const MixScene target =
        withWaiting(ports_.desk.scene(), optical_.waiting);
    const auto steps = scene::transition(
        ports_.desk.scene(), target, ports_.banks.soundingBoost());
    // A failure is undone by the playback; the output waits closed.
    if (moveTo(ports_, playback_, {target, steps})) {
        optical_.waiting.reset();
    }
}

// uses-cert: stamp GOLD 8136-0326-9B6F-C0FC
void SceneDesk::retryOptical()
{
    if (optical_.due && optical_.open && readyOf(ports_, playback_)) {
        relight();
    }
}

// uses-cert: stamp GOLD FEC6-CBF2-DDE4-3A55
std::expected<void, DspError> SceneDesk::apply(const EditScene& wanted)
{
    const std::span<const scene::SceneChange> changes = wanted.changes;
    const auto outcome = scene::SceneRules::apply(
        ports_.desk.scene(), changes, ports_.banks.soundingBoost(),
        ports_.inputs);
    if (!outcome || std::ranges::any_of(changes, movesVolume)) {
        return std::unexpected(DspError::BadArgument);
    }
    return moveTo(ports_, playback_, {outcome->scene, outcome->steps})
        .transform([this, changes] {
            origin_.withheld.reset();
            if (const auto asked = powerAsked(changes)) {
                optical_ = {*asked, std::nullopt, optical_.open};
            }
            if (const auto mute = muteAsked(changes);
                mute && optical_.waiting) {
                optical_.waiting = mute;
            }
        });
}

// uses-cert: stamp GOLD 9C6E-9642-CCA3-060C
std::expected<void, DspError> SceneDesk::apply(const RecallScene& wanted)
{
    const MixScene target =
        keepingVolume(ports_.desk.scene(), wanted.scene);
    if (!scene::SceneRules::admits(ports_.desk.scene(), target,
                                   ports_.inputs)) {
        return std::unexpected(DspError::BadArgument);
    }
    const auto steps = scene::transition(
        ports_.desk.scene(), target, ports_.banks.soundingBoost());
    const Done done = moveTo(ports_, playback_, {target, steps});
    return done.transform([this, &wanted, &target] {
        if (optical_.waiting) {
            optical_.waiting = target.output(MixerOutput::Toslink).mute;
        }
        origin_ = {Named{wanted.id, withWaiting(target, optical_.waiting)},
                   std::nullopt};
    });
}

}  // namespace dsp::mixer
