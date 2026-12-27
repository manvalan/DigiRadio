// uses-cert: stamp-file GOLD 42F7-9B4C-501C-8C40
/// @file
/// Views, scene edits and scene slots.

#include "api/api_constants.hpp"
#include "dsp_ports/scene_mixer_adapter.hpp"

#include <array>
#include <cstddef>
#include <utility>
#include <variant>
#include <vector>

#include "dsp/custom_scene.hpp"
#include "dsp/curve_boost.hpp"
#include "dsp/factory_scenes.hpp"
#include "dsp/headroom_rule.hpp"
#include "dsp/scene_rules.hpp"
#include "dsp_ports/dsp_ports_constants.hpp"

namespace dsp_ports {

namespace {

namespace mixer = dsp::mixer;
using Level = core::Level<core::ddB>;

constexpr std::chrono::milliseconds kReplyTime{api::kPortReplyTimeoutMs};

static_assert(kSceneCommandTimeout < kReplyTime,
              "recall must answer within the reply time of the port");

/// The volume and then the strips: what every request can wait, also when
/// the held sound refuses one of the two.
static_assert(kVolumeTimeout + kSceneCommandTimeout < kReplyTime,
              "apply must answer within the reply time of the port");

/// An open point: when the strips fail after the volume moved, its way back
/// is one more volume command, and the chain is longer than the reply time.
/// No command can be sent without waiting for its answer, and the request
/// may not be refused for it. It never exceeds the reply time by more than
/// that last wait.
constexpr auto kApplyWithWayBack =
    kVolumeTimeout + kSceneCommandTimeout + kVolumeTimeout;
static_assert(kApplyWithWayBack > kReplyTime
                  && kApplyWithWayBack - kReplyTime < kVolumeTimeout,
              "the way back of the volume is the only wait past the reply");

/// A request split in the volume and the strips of the program.
// uses-cert: stamp GOLD 4D74-1374-6B05-531F
struct Wanted {
    std::optional<Level> volume;
    std::vector<mixer::scene::SceneChange> strips;
};

// uses-cert: stamp GOLD C804-CF74-73BF-5F74
Wanted split(std::span<const mixer::scene::SceneChange> changes)
{
    Wanted wanted;
    for (const mixer::scene::SceneChange& change : changes) {
        const auto* level =
            std::get_if<mixer::scene::SetOutputLevel>(&change);
        if (level && level->output == dsp::MixerOutput::BtSpeaker) {
            wanted.volume = level->level.value();
        } else {
            wanted.strips.push_back(change);
        }
    }
    return wanted;
}

/// Whether the request was refused by the held sound.
// uses-cert: stamp GOLD 527E-85B4-E74C-C65B
bool isHeld(api::SoundRefusal refusal)
{
    return api::heldFailureOf(refusal).has_value();
}

/// Which inputs may be opened, as the app is shown them.
// uses-cert: stamp GOLD 76C7-1C2C-0801-72B0
std::array<mixer::InputAvailability, dsp::kMixerStripCount> availabilityOf(
    const mixer::IInputAvailability& inputs)
{
    std::array<mixer::InputAvailability, dsp::kMixerStripCount> shown{};
    for (std::size_t at = 0; at < shown.size(); ++at) {
        shown[at] = inputs.of(static_cast<dsp::MixerInput>(at));
    }
    return shown;
}

/// What the app is told of a scene the rules refuse.
// uses-cert: stamp GOLD AB7D-B213-C4C7-E034
api::SoundRefusal refusalOfScene(const mixer::scene::SceneRefusal& refusal)
{
    const auto* input =
        std::get_if<mixer::scene::InputNotSelectable>(&refusal);
    return input != nullptr ? api::unavailableRefusalOf(input->input)
                            : api::SoundRefusal::AlwaysOn;
}

/// What the rules say of the strips, before anything is asked.
// uses-cert: stamp GOLD FB37-9F5A-2C23-C843
Answer checked(const dsp::PlayingSound& playing,
    std::span<const mixer::scene::SceneChange> changes,
    const mixer::IInputAvailability& inputs)
{
    const auto outcome = mixer::scene::SceneRules::apply(
        playing.scene, changes, dsp::largestBoost(playing.curve), inputs);
    if (!outcome) {
        return std::unexpected(refusalOfScene(outcome.error()));
    }
    return {};
}

/// The scene to recall, unless the one that plays may not give way to it.
// uses-cert: stamp GOLD 60CE-6237-A18E-15EC
std::expected<mixer::MixScene, api::SoundRefusal> admitted(
    const dsp::PlayingSound& playing, const mixer::MixScene& strips,
    const mixer::IInputAvailability& inputs)
{
    return mixer::scene::SceneRules::admits(playing.scene, strips, inputs)
        .transform_error(refusalOfScene)
        .transform([&strips] { return strips; });
}

/// What the app is told of a volume the v5.1 mixer refused.
// uses-cert: stamp GOLD 17C4-4585-E3D6-FEFD
api::SoundRefusal refusalOfVolume(dsp::MixerRefusal refusal)
{
    if (const auto held = api::heldFailureOf(refusal)) {
        return *api::soundRefusalOf(*held);
    }
    if (refusal == dsp::MixerRefusal::AnalogOff) {
        return api::SoundRefusal::AnalogOff;
    }
    return refusal == dsp::MixerRefusal::OutOfRange
        ? api::SoundRefusal::OutOfRange
        : api::SoundRefusal::Busy;
}

/// The name the mixer shows: while an input of the stored scene is kept
/// closed, that of the stored scene, though its strips are not all played.
// uses-cert: stamp GOLD EC6D-8EBD-C177-46A5
api::ActiveScene shownName(const dsp::PlayingSound& playing)
{
    if (!playing.withheld) {
        return playing.named;
    }
    const auto* id =
        std::get_if<mixer::SceneId>(&playing.withheld->recorded);
    return id != nullptr ? api::ActiveScene{*id} : std::nullopt;
}

}  // namespace

// uses-cert: stamp GOLD 5945-294C-EE74-47EE
api::SceneMixerView SceneMixerAdapter::view() const
{
    const dsp::PlayingSound playing = playingOf(ports_.desk);
    mixer::OutputStrip speaker =
        playing.scene.output(dsp::MixerOutput::BtSpeaker);
    speaker.level = *mixer::ChannelGain::make(volume());
    return {*playing.scene.withOutput(dsp::MixerOutput::BtSpeaker, speaker),
            activeOf(shownName(playing)),
            mixer::headroomFor(playing.scene.openInputs(),
                               dsp::largestBoost(playing.curve)),
            playing.listening, availabilityOf(ports_.inputs)};
}

// uses-cert: stamp GOLD D510-EA87-94D1-5A96
api::SceneShelfView SceneMixerAdapter::scenes() const
{
    api::SceneShelfView shelf{activeOf(playingOf(ports_.desk).named), {}};
    for (std::size_t at = 0; at < shelf.user.size(); ++at) {
        const auto slot = mixer::UserSceneSlot::make(static_cast<
            std::uint8_t>(at + mixer::UserSceneSlotRange::kMin));
        const auto held = ports_.scenes.load(*slot);
        shelf.user[at] = held && *held ? api::SlotUse::Used
                                       : api::SlotUse::Empty;
    }
    return shelf;
}

// uses-cert: stamp GOLD 9F43-2D0B-31CE-2850
Answer SceneMixerAdapter::apply(
    std::span<const mixer::scene::SceneChange> changes)
{
    const Wanted wanted = split(changes);
    const Level before = volume();
    return readyOf(ports_.desk)
        .and_then([this, &wanted] {
            return checked(
                playingOf(ports_.desk), wanted.strips, ports_.inputs);
        })
        .and_then([this, &wanted, before]() -> Answer {
            const Answer moved =
                moveVolume(wanted.volume.value_or(before));
            if (!moved && !isHeld(moved.error())) {
                return moved;
            }
            // A held sound refuses the raise, not what the strips close.
            const Answer edited = editStrips(wanted.strips, before);
            return moved ? edited : moved;
        });
}

/// The volume goes back where it was when the strips are refused, except a
/// lowering made while the sound is held: what closes stays.
// uses-cert: stamp GOLD 6342-63ED-B1A8-0367
Answer SceneMixerAdapter::editStrips(
    const std::vector<mixer::scene::SceneChange>& strips, Level before)
{
    if (strips.empty()) {
        return {};
    }
    const Answer done = sendToDesk(ports_.desk,
        mixer::MixCommand{mixer::EditScene{strips}}, kSceneCommandTimeout);
    if (!done && !(isHeld(done.error()) && volume() < before)) {
        static_cast<void>(moveVolume(before));
    }
    return done;
}

// uses-cert: stamp GOLD 4446-3225-3673-61FB
Answer SceneMixerAdapter::recall(const mixer::SceneId& scene)
{
    return readyOf(ports_.desk)
        .and_then([this, &scene] { return sceneOf(scene); })
        .and_then([this](const mixer::MixScene& strips) {
            return admitted(
                playingOf(ports_.desk), strips, ports_.inputs);
        })
        .and_then([this, &scene](const mixer::MixScene& strips) {
            return sendToDesk(ports_.desk,
                mixer::MixCommand{mixer::RecallScene{scene, strips}},
                kSceneCommandTimeout);
        });
}

// uses-cert: stamp GOLD B329-EF05-4EED-AE50
Answer SceneMixerAdapter::save(mixer::UserSceneSlot slot)
{
    return readyOf(ports_.desk).and_then([this, slot]() -> Answer {
        const auto kept =
            dsp::CustomScene::of(playingOf(ports_.desk).scene);
        if (!ports_.scenes.save(slot, kept.scene())) {
            return std::unexpected(api::SoundRefusal::StoreFailed);
        }
        return {};
    });
}

// uses-cert: stamp GOLD 007B-41B0-FE1B-31E8
Answer SceneMixerAdapter::clear(mixer::UserSceneSlot slot)
{
    return sceneOf(slot).and_then(
        [this, slot](const mixer::MixScene&) -> Answer {
            if (!ports_.scenes.clear(slot)) {
                return std::unexpected(api::SoundRefusal::StoreFailed);
            }
            return {};
        });
}

/// A slot emptied since is no longer the name of what plays.
// uses-cert: stamp GOLD BB44-F9D7-45CD-5547
api::ActiveScene SceneMixerAdapter::activeOf(
    const api::ActiveScene& named) const
{
    const auto* slot = named
        ? std::get_if<mixer::UserSceneSlot>(&*named)
        : nullptr;
    if (slot && ports_.scenes.condition(*slot) == StoredCondition::Empty) {
        return std::nullopt;
    }
    return named;
}

// uses-cert: stamp GOLD C4DD-B569-94B0-1516
std::expected<mixer::MixScene, api::SoundRefusal> SceneMixerAdapter::sceneOf(
    const mixer::SceneId& scene) const
{
    if (const auto* factory = std::get_if<mixer::FactoryScene>(&scene)) {
        return mixer::factoryScene(*factory);
    }
    const auto held =
        ports_.scenes.load(std::get<mixer::UserSceneSlot>(scene));
    if (!held) {
        return std::unexpected(api::SoundRefusal::StoreFailed);
    }
    if (!*held) {
        return std::unexpected(api::SoundRefusal::UnknownScene);
    }
    return **held;
}

// uses-cert: stamp GOLD 1C08-D3CD-22DA-FBC2
Level SceneMixerAdapter::volume() const
{
    return ports_.speaker.view()
        .state.output(dsp::MixerOutput::BtSpeaker)
        .level.value();
}

/// The same level asked again is no command.
// uses-cert: stamp GOLD 8F96-C301-80DE-3D9D
Answer SceneMixerAdapter::moveVolume(Level level)
{
    if (level == volume()) {
        return {};
    }
    const std::array<dsp::MixerChange, 1> change{
        dsp::mixer::SetOutputLevel{dsp::MixerOutput::BtSpeaker, level}};
    return ports_.speaker.apply(change).transform_error(refusalOfVolume);
}

}  // namespace dsp_ports
