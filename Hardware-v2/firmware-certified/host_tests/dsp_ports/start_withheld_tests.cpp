// uses-cert: stamp-file GOLD 5F13-2FE0-F359-6F4F
/// @file
/// A stored sound with an input open that may not be used, from its record
/// through the DSP task on a fake chip and back to the keeper.

#include <gtest/gtest.h>

#include <functional>
#include <string>
#include <string_view>
#include <thread>
#include <utility>

#include "api/scene_mixer_codec.hpp"
#include "dsp/factory_presets.hpp"
#include "dsp/factory_scenes.hpp"
#include "dsp/start_admission.hpp"
#include "dsp_ports/active_sound_keeper.hpp"
#include "dsp_ports/dsp_health_section.hpp"
#include "dsp_ports/scene_mixer_adapter.hpp"
#include "dsp_ports/selectable_inputs.hpp"
#include "dsp_ports/stored_sound.hpp"
#include "instant_at.hpp"
#include "../section_text.hpp"
#include "dsp_ports/sound_store_constants.hpp"
#include "services/fake_key_value_store.hpp"
#include "sound_desk_bench.hpp"
#include "sound_store_test_constants.hpp"
#include "svc/source_selectability.hpp"
#include "task_bench.hpp"
#include "task_thread.hpp"

namespace {

namespace mixer = dsp::mixer;
using sound_store_test::kStart;
using test_time::at;

/// What the dsp member of the health card says after its command times with
/// the Bluetooth input kept closed.
constexpr std::string_view kBluetoothWithheld =
    R"(,"withheld_input":"bluetooth"})";

/// The same with nothing kept closed.
constexpr std::string_view kNothingWithheld = "}";

/// The strips of the radio with the Bluetooth input open beside it.
// uses-cert: stamp GOLD CE92-7CFD-7BCD-1AD4
mixer::MixScene radioAndBluetooth()
{
    return mixer::factoryScene(mixer::FactoryScene::Radio).withInput(
        dsp::MixerInput::Bluetooth,
        {mixer::kUnityChannel, dsp::MuteState::Passing});
}

/// A radio started from a record of that scene, the module sending sound.
// uses-cert: stamp GOLD A08E-68DE-FD01-0554
struct StartedFromRecord {
    // uses-cert: stamp GOLD 44FE-55AB-C8CE-A970
    explicit StartedFromRecord(const dsp::ActiveScene& scene =
        dsp::CustomScene::of(radioAndBluetooth()))
    {
        const dsp::ActiveSoundState saved{
            scene, dsp::FactoryPreset::Neutral, mixer::OutputPower::Off};
        active.load();
        EXPECT_TRUE(active.take(saved, at(kStart)));
        active.tick(at(kStart) + dsp_ports::kActiveSoundWriteDelay);
        EXPECT_EQ(store.state().writes, 1U);
        bench.sound.mixing.available.real = &inputs;
        bench.sound.mixing.scenes.seed(dsp_ports::startSound(
            {active, records.scenes, records.presets, records.outputs,
             dsp::SourceIndex::Radio}).sound);
        bench.task.tick();
    }

    /// The keeper sees the sound and stays quiet long enough to write.
    // uses-cert: stamp GOLD 48D0-DE77-9DEC-6768
    void later()
    {
        keeper.tick(at(kStart));
        keeper.tick(at(kStart) + dsp_ports::kActiveSoundWriteDelay);
    }

    /// The DSP task and the keeper go round for a long time.
    // uses-cert: stamp GOLD 9FDB-82D5-B5AB-17A9
    void quietRounds()
    {
        auto now = at(sound_store_test::kMuchLater);
        for (std::size_t round = 0; round < sound_store_test::kQuietRounds;
             ++round) {
            bench.task.tick();
            keeper.tick(now);
            now = now + dsp_ports::kActiveSoundWriteDelay;
        }
    }

    /// The "dsp" member of the health card as it is now, after its command
    /// times.
    // uses-cert: stamp GOLD 9ABD-3604-326D-C9A1
    std::string dspHealth() const
    {
        dsp_ports::DspHealthSection section;
        section.bind(bench.snapshot);
        const auto text =
            boot_test::textOf(section.renderValue()).value_or("");
        const auto times = text.find('}');
        return times == std::string::npos ? text : text.substr(times + 1);
    }

    /// The v6 mixer as GET answers it now.
    // uses-cert: stamp GOLD 8672-0E37-E9AD-9223
    api::SceneMixerView shown()
    {
        dsp_ports::test::FakeSpeaker speaker;
        const dsp_ports::SceneMixerAdapter mixing{
            {{bench.mailbox, bench.snapshot}, speaker, records.scenes,
             inputs}};
        return mixing.view();
    }

    /// The active scene as GET of the mixer and GET of the scenes answer
    /// it now, in that order.
    // uses-cert: stamp GOLD 7359-2DEE-5F48-23E5
    std::pair<api::ActiveScene, api::ActiveScene> activeOnBothRoutes()
    {
        dsp_ports::test::FakeSpeaker speaker;
        const dsp_ports::SceneMixerAdapter mixing{
            {{bench.mailbox, bench.snapshot}, speaker, records.scenes,
             inputs}};
        return {mixing.view().active, mixing.scenes().active};
    }

    station_test::FakeKeyValueStore store;
    dsp_ports::ActiveSoundStore active{store};
    dsp_ports::SoundRecords records{store};
    dsp_ports::SelectableInputs inputs{svc::kRoleSelectability};
    dsp::test::TaskBench bench;
    dsp_ports::ActiveSoundKeeper keeper{bench.snapshot, active, records};
};

/// The level the playing sound has for the input.
// uses-cert: stamp GOLD 0DFF-D617-A513-37A1
mixer::ChannelGain levelOf(const StartedFromRecord& rig,
                           dsp::MixerInput input)
{
    return rig.bench.snapshot.sound()->scene.input(input).level;
}

/// A person's PUT of the mixer, the DSP task running beside it.
// uses-cert: stamp GOLD 5F42-154A-E390-6E12
dsp_ports::Answer put(StartedFromRecord& rig, std::string_view body)
{
    const auto changes = api::parseSceneChanges(body);
    if (!changes) {
        return std::unexpected(api::SoundRefusal::OutOfRange);
    }
    dsp_ports::test::FakeSpeaker speaker;
    dsp_ports::SceneMixerAdapter mixing{
        {{rig.bench.mailbox, rig.bench.snapshot}, speaker,
         rig.records.scenes, rig.inputs}};
    const std::jthread task{
        dsp_ports::test::runTask, std::ref(rig.bench.task)};
    return mixing.apply(*changes);
}

/// How many strips of the body are shown as not available.
// uses-cert: stamp GOLD E57B-9F15-0C38-EE99
std::size_t unavailableStrips(const std::string& body)
{
    const std::string_view shown = R"("available":false)";
    std::size_t found = 0;
    for (auto at = body.find(shown); at != std::string::npos;
         at = body.find(shown, at + shown.size())) {
        ++found;
    }
    return found;
}

/// A record of the Bluetooth scene, and a published sound of it with every
/// input closed, fed to the keeper with no DSP side.
// uses-cert: stamp GOLD A132-0938-34F5-F2E2
struct PublishedClosed {
    // uses-cert: stamp GOLD 9F90-78CC-FBB2-9C42
    PublishedClosed()
    {
        active.load();
        EXPECT_TRUE(active.take(
            {stored, dsp::FactoryPreset::Neutral, mixer::OutputPower::Off},
            at(kStart)));
        active.tick(at(kStart) + dsp_ports::kActiveSoundWriteDelay);
    }

    /// The writes of the record after the keeper has seen that sound.
    // uses-cert: stamp GOLD 6AF2-9231-97EA-22AB
    std::size_t writesAfter(const dsp::PlayingSound& playing)
    {
        snapshot.publishSound(playing);
        keeper.tick(at(kStart));
        keeper.tick(at(kStart) + dsp_ports::kActiveSoundWriteDelay);
        return store.state().writes;
    }

    /// The sound of the radio strips with every input closed.
    // uses-cert: stamp GOLD A007-8429-29F4-8468
    static dsp::PlayingSound closed()
    {
        return {mixer::inputsClosed(
                    mixer::factoryScene(mixer::FactoryScene::Radio)),
                std::nullopt, dsp::MixerInput::Radio,
                dsp::factoryCurve(dsp::FactoryPreset::Neutral),
                dsp::PresetId{dsp::FactoryPreset::Neutral},
                {mixer::OutputPower::Off}};
    }

    const dsp::ActiveScene stored{
        mixer::SceneId{mixer::FactoryScene::Bluetooth}};
    station_test::FakeKeyValueStore store;
    dsp_ports::ActiveSoundStore active{store};
    dsp_ports::SoundRecords records{store};
    dsp::AudioSnapshot snapshot;
    dsp_ports::ActiveSoundKeeper keeper{snapshot, active, records};
};

}  // namespace

/// The record follows the published sound only once nothing of the stored
/// scene is held back.
// uses-cert: stamp GOLD 2C31-DB03-8CC5-4B62
TEST(StartWithheld, TheKeeperKeepsTheStoredSceneThatTheSoundHoldsBack)
{
    PublishedClosed rig;
    const auto writes = rig.store.state().writes;
    auto playing = PublishedClosed::closed();
    playing.withheld =
        dsp::Withheld{dsp::MixerInput::Bluetooth, rig.stored};

    EXPECT_EQ(rig.writesAfter(playing), writes);
    playing.withheld.reset();
    EXPECT_GT(rig.writesAfter(playing), writes);
}

/// The same when the whole scene was refused, with no input to name.
// uses-cert: stamp GOLD A916-BB5F-76B2-C205
TEST(StartWithheld, TheKeeperKeepsTheStoredSceneThatWasRefused)
{
    PublishedClosed rig;
    const auto writes = rig.store.state().writes;
    auto playing = PublishedClosed::closed();
    playing.withheld = dsp::Withheld{dsp::SceneRefused{}, rig.stored};

    EXPECT_EQ(rig.writesAfter(playing), writes);
    EXPECT_EQ(rig.active.state().scene, rig.stored);
}

/// The input that may not be used starts closed; the rest plays as saved.
// uses-cert: stamp GOLD 8FEB-261F-0E34-0623
TEST(StartWithheld, TheUnavailableInputStartsClosedAndTheRestIsApplied)
{
    const StartedFromRecord rig;

    EXPECT_TRUE(mixer::isClosed(levelOf(rig, dsp::MixerInput::Bluetooth)));
    EXPECT_EQ(levelOf(rig, dsp::MixerInput::Radio), mixer::kUnityChannel);
}

/// The record is left for the first save of a person, and health says which
/// input was closed.
// uses-cert: stamp GOLD 4E4F-BCFE-5E4F-AA53
TEST(StartWithheld, TheRecordIsNotRewrittenAndHealthSaysWhy)
{
    StartedFromRecord rig;
    const auto writes = rig.store.state().writes;

    rig.later();

    EXPECT_EQ(rig.store.state().writes, writes);
    EXPECT_EQ(rig.dspHealth(), kBluetoothWithheld);
}

/// A change of a person replaces the record, and health stops saying it.
// uses-cert: stamp GOLD 3BBD-A0FC-8243-2282
TEST(StartWithheld, TheFirstChangeOfAPersonIsRecorded)
{
    StartedFromRecord rig;
    const auto writes = rig.store.state().writes;

    ASSERT_TRUE(rig.bench.served(mixer::MixCommand{mixer::EditScene{
        {mixer::scene::SetInputLevel{
            dsp::MixerInput::Esp32, mixer::kUnityChannel}}}}));
    rig.later();

    EXPECT_GT(rig.store.state().writes, writes);
    EXPECT_EQ(rig.dspHealth(), kNothingWithheld);
}

/// A curve is not a change of the strips: the stored scene is kept.
// uses-cert: stamp GOLD 95ED-5E6B-DA2D-A219
TEST(StartWithheld, AChangeOfTheCurveKeepsTheStoredScene)
{
    StartedFromRecord rig;
    const auto stored = rig.active.state().scene;
    const auto rock = dsp::factoryCurve(dsp::FactoryPreset::Rock);

    ASSERT_TRUE(rig.bench.served(mixer::MixCommand{
        mixer::ShapeEq{rock, dsp::FactoryPreset::Rock}}));
    rig.later();

    EXPECT_EQ(rig.active.state().scene, stored);
    EXPECT_EQ(rig.dspHealth(), kBluetoothWithheld);
}

/// A scene stored by name keeps its name in the record, while the radio
/// does not say that it plays it.
// uses-cert: stamp GOLD 0541-DA3D-AD28-CA9C
TEST(StartWithheld, ANamedSceneKeepsItsNameInTheRecordOnly)
{
    const dsp::ActiveScene stored{
        mixer::SceneId{mixer::FactoryScene::Bluetooth}};
    StartedFromRecord rig{stored};
    const auto writes = rig.store.state().writes;

    rig.later();

    EXPECT_EQ(rig.store.state().writes, writes);
    EXPECT_EQ(rig.active.state().scene, stored);
    EXPECT_FALSE(rig.bench.snapshot.sound()->named.has_value());
    EXPECT_EQ(rig.dspHealth(), kBluetoothWithheld);
}

/// With no input kept closed the member is an empty object.
// uses-cert: stamp GOLD 8D93-CF1B-CD92-9242
TEST(StartWithheld, HealthHasNoFieldWhenNothingIsWithheld)
{
    const StartedFromRecord rig{dsp::CustomScene::of(
        mixer::factoryScene(mixer::FactoryScene::Radio))};

    EXPECT_EQ(rig.dspHealth(), kNothingWithheld);
}

/// Nothing of the record is written while nobody touches the strips.
// uses-cert: stamp GOLD 5EA8-8155-B5BB-F36D
TEST(StartWithheld, NothingIsWrittenOverManyRounds)
{
    StartedFromRecord rig;
    const auto writes = rig.store.state().writes;

    rig.quietRounds();

    EXPECT_EQ(rig.store.state().writes, writes);
    EXPECT_EQ(rig.dspHealth(), kBluetoothWithheld);
}

/// One change of a person is one write, however long the radio stays on.
// uses-cert: stamp GOLD 5ABE-AF73-BF6E-C5C3
TEST(StartWithheld, OneChangeOfAPersonIsOneWrite)
{
    StartedFromRecord rig;
    const auto writes = rig.store.state().writes;

    ASSERT_TRUE(rig.bench.served(mixer::MixCommand{mixer::EditScene{
        {mixer::scene::SetInputLevel{
            dsp::MixerInput::Esp32, mixer::kUnityChannel}}}}));
    rig.later();
    rig.quietRounds();

    EXPECT_EQ(rig.store.state().writes, writes + 1);
}

/// GET names the stored scene, and says in the same answer that its input
/// is not available and is closed.
// uses-cert: stamp GOLD 6ED3-A083-0336-AC2A
TEST(StartWithheld, TheMixerShowsTheStoredSceneAndTheInputThatIsNotPlaying)
{
    StartedFromRecord rig{dsp::ActiveScene{
        mixer::SceneId{mixer::FactoryScene::Bluetooth}}};

    const auto view = rig.shown();
    const auto body = api::serializeSceneMixer(view, std::nullopt);

    const auto at = static_cast<std::size_t>(dsp::MixerInput::Bluetooth);
    EXPECT_EQ(view.active, mixer::SceneId{mixer::FactoryScene::Bluetooth});
    EXPECT_EQ(view.available[at], mixer::InputAvailability::Unavailable);
    EXPECT_TRUE(mixer::isClosed(
        view.scene.input(dsp::MixerInput::Bluetooth).level));
    EXPECT_NE(body.find(R"("scene":{"kind":"factory","id":"bluetooth"})"),
              std::string::npos) << body;
    EXPECT_NE(body.find(R"("available":false)"), std::string::npos) << body;
}

/// A scene stored without a name is still shown as custom.
// uses-cert: stamp GOLD 2AC6-0A10-A7C0-08CD
TEST(StartWithheld, AStoredSceneWithoutANameIsShownAsCustom)
{
    StartedFromRecord rig;

    EXPECT_EQ(rig.shown().active, std::nullopt);
}

/// With an input kept closed both routes say the stored scene is active.
// uses-cert: stamp GOLD 7D29-948B-D1E3-CF8D
TEST(StartWithheld, BothRoutesNameTheStoredSceneWhileAnInputIsWithheld)
{
    const mixer::SceneId named{mixer::FactoryScene::Bluetooth};
    StartedFromRecord rig{dsp::ActiveScene{named}};

    const auto [mixerActive, shelfActive] = rig.activeOnBothRoutes();

    EXPECT_EQ(mixerActive, named);
    EXPECT_EQ(shelfActive, mixerActive);
}

/// With nothing kept closed the two routes say the same too.
// uses-cert: stamp GOLD 74D4-149F-D95F-466B
TEST(StartWithheld, BothRoutesNameTheSceneThatPlays)
{
    const mixer::SceneId named{mixer::FactoryScene::WebRadio};
    StartedFromRecord rig{dsp::ActiveScene{named}};

    const auto [mixerActive, shelfActive] = rig.activeOnBothRoutes();

    EXPECT_EQ(mixerActive, named);
    EXPECT_EQ(shelfActive, mixerActive);
}

/// A scene stored without a name is custom on both routes.
// uses-cert: stamp GOLD 49ED-7CB0-07AD-73AB
TEST(StartWithheld, BothRoutesSayCustomForASceneStoredWithoutAName)
{
    StartedFromRecord rig;

    const auto [mixerActive, shelfActive] = rig.activeOnBothRoutes();

    EXPECT_EQ(mixerActive, std::nullopt);
    EXPECT_EQ(shelfActive, mixerActive);
}

/// The strip of the input kept closed is the one not available. An input a
/// person closes stays available, at the closed level.
// uses-cert: stamp GOLD 991A-6B6B-C651-706A
TEST(StartWithheld, AnInputClosedByAPersonStaysAvailable)
{
    StartedFromRecord rig;
    const auto radio = static_cast<std::size_t>(dsp::MixerInput::Radio);
    const auto phone = static_cast<std::size_t>(dsp::MixerInput::Bluetooth);
    const auto atStart = rig.shown();
    EXPECT_EQ(atStart.available[phone],
              mixer::InputAvailability::Unavailable);
    EXPECT_EQ(unavailableStrips(
                  api::serializeSceneMixer(atStart, std::nullopt)), 1U);

    ASSERT_TRUE(put(rig, R"({"inputs":[{"id":"radio","level_db":-80}]})"));
    const auto view = rig.shown();
    const auto body = api::serializeSceneMixer(view, std::nullopt);

    EXPECT_TRUE(mixer::isClosed(
        view.scene.input(dsp::MixerInput::Radio).level));
    EXPECT_EQ(view.available[radio], mixer::InputAvailability::Available);
    EXPECT_EQ(unavailableStrips(body), 1U) << body;
}
