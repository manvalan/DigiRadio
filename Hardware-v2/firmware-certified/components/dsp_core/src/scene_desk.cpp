// uses-cert: stamp-file GOLD BD59-AE6B-FC13-4EB9
/// @file
/// The commands on the sound that plays.

#include "dsp/scene_desk.hpp"

#include <algorithm>
#include <cstddef>
#include <variant>

#include "dsp/factory_scenes.hpp"
#include "dsp/scene_apply.hpp"
#include "dsp/scene_rules.hpp"
#include "dsp/scene_transition.hpp"

namespace dsp::mixer {

namespace {

using Done = std::expected<void, DspError>;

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

}  // namespace

// uses-cert: stamp GOLD BA83-2835-750A-1E66
SceneDesk::SceneDesk(const SceneDeskPorts& ports)
    : ports_(ports),
      playback_(ports.writers),
      named_(Named{FactoryScene::Radio, ports.desk.scene()}),
      corrections_{SpeakerCorrection::flat(MixerOutput::BtSpeaker),
                   SpeakerCorrection::flat(MixerOutput::Toslink),
                   SpeakerCorrection::flat(MixerOutput::Esp32)}
{
}

// uses-cert: stamp GOLD 5160-9B34-C0DC-B61A
std::expected<void, DspError> SceneDesk::run(const MixCommand& command)
{
    return ready().and_then([this, &command] {
        return std::visit(
            [this](const auto& wanted) { return apply(wanted); }, command);
    });
}

// uses-cert: stamp GOLD 60D1-E952-F21B-9B1B
std::expected<void, DspError> SceneDesk::listen(SourceIndex source)
{
    return playback_.settle().and_then([this, source] {
        const Done done = ports_.desk.listen(source);
        follow();
        return done;
    });
}

// uses-cert: stamp GOLD 063A-27D9-034A-C68B
PlayingSound SceneDesk::playing() const
{
    const bool kept = named_ && named_->strips == ports_.desk.scene();
    return {ports_.desk.scene(),
            kept ? std::optional{named_->id} : std::nullopt,
            ports_.desk.listened(), ports_.features.curve(),
            ports_.features.preset(), optical_};
}

/// Nothing left part way by a source change or by a scene.
// uses-cert: stamp GOLD 6F74-B24C-AEEE-9601
std::expected<void, DspError> SceneDesk::ready()
{
    return ports_.desk.settle().and_then(
        [this] { return playback_.settle(); });
}

/// The curve's headroom follows the inputs that are open.
// uses-cert: stamp GOLD 8F07-BAC8-5AB7-A319
void SceneDesk::follow()
{
    ports_.features.room(ports_.desk.scene().openInputs());
}

// uses-cert: stamp GOLD 4D40-6CC9-391A-6E1F
std::expected<void, DspError> SceneDesk::move(
    const MixScene& target, std::span<const scene::SceneStep> steps)
{
    const Done done = playback_.play(
        {ports_.desk.scene(), steps, ports_.banks.soundingBoost()});
    if (done) {
        ports_.desk.adopt(target);
        follow();
    }
    return done;
}

// uses-cert: stamp GOLD D8AF-BA73-23B9-CBB9
std::expected<void, DspError> SceneDesk::apply(const EditScene& wanted)
{
    const std::span<const scene::SceneChange> changes = wanted.changes;
    const auto outcome = scene::SceneRules::apply(
        ports_.desk.scene(), changes, ports_.banks.soundingBoost());
    if (!outcome || std::ranges::any_of(changes, movesVolume)) {
        return std::unexpected(DspError::BadArgument);
    }
    return move(outcome->scene, outcome->steps)
        .transform([this, changes] {
            optical_ = powerAsked(changes).value_or(optical_);
        });
}

// uses-cert: stamp GOLD C4F3-E3B1-A7F1-2576
std::expected<void, DspError> SceneDesk::apply(const RecallScene& wanted)
{
    const MixScene target =
        keepingVolume(ports_.desk.scene(), wanted.scene);
    const auto steps = scene::transition(
        ports_.desk.scene(), target, ports_.banks.soundingBoost());
    return move(target, steps).transform([this, &wanted, &target] {
        named_ = Named{wanted.id, target};
    });
}

// uses-cert: stamp GOLD A17E-D204-8641-0DF4
std::expected<void, DspError> SceneDesk::apply(const ShapeEq& wanted)
{
    follow();
    return ports_.features.shape(wanted.curve, wanted.preset);
}

/// A correction that fails is replaced again by the one before, so that the
/// output is not left with stages of two.
// uses-cert: stamp GOLD 5D0E-36C7-9441-BA48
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
