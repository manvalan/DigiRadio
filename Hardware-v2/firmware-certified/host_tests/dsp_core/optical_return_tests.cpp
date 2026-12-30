// uses-cert: stamp-file GOLD 25D4-BAD3-51AB-C1F6
/// @file
/// Host tests of the stored wish of the optical output, over the DSP task
/// and the real switch of the transmitter: it comes back only from a tick
/// of a started program that nothing holds.

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <ranges>
#include <vector>

#include "dsp/shipped_strip_constants.hpp"
#include "optical_bench.hpp"

namespace {

using namespace dsp::test;
using dsp::HoldReason;
using dsp::MixerOutput;
using dsp::MuteState;
using dsp::mixer::OutputPower;
namespace scene = dsp::mixer::scene;

/// The reasons the test holds itself; the tick holds the other two.
constexpr std::array kGivenHolds{HoldReason::Stopping,
    HoldReason::SleepFade, HoldReason::Restart, HoldReason::Standby};

/// The volume cell of that input.
// uses-cert: stamp GOLD 6E3A-EBC0-0DC5-8A66
std::uint16_t volumeCell(dsp::MixerInput input)
{
    return dsp::mixer::kInputVolumeCells[static_cast<std::size_t>(input)]
        .left;
}

/// The wish stored, the radio listened and the try owed to the next tick;
/// then that volume cell refuses every load.
// uses-cert: stamp GOLD 3F28-E002-2C93-DFB7
void owedWithDeadCell(ReturnBench& bench, dsp::MixerInput dead)
{
    bench.seed(OutputPower::On);
    bench.listen();
    bench.board.bus.refuse(dsp::test::LoadFault{volumeCell(dead),
                                                std::nullopt});
}

/// The tick switches nothing on while the change cannot be settled, and
/// switches on once it can.
// uses-cert: stamp GOLD 2B1E-A44C-3031-B135
void expectSettledFirst(ReturnBench& bench)
{
    bench.idle();
    EXPECT_EQ(bench.switchedOn(), 0);
    bench.board.bus.refuse(std::nullopt);
    bench.task.tick();
    EXPECT_EQ(bench.switchedOn(), 1);
}

/// A download under no hold, and the quiet ticks after it.
// uses-cert: stamp GOLD C178-DB95-D741-BE0A
void downloadAndWait(ReturnBench& bench)
{
    bench.download();
    bench.idle();
}

/// A download while that reason holds, then the release of it.
// uses-cert: stamp GOLD A836-4588-328C-9BD1
void expectWaitsFor(HoldReason reason)
{
    ReturnBench bench;
    bench.lit();
    bench.hold.hold(reason);
    bench.download();
    const std::size_t written = bench.board.bus.writes().size();
    bench.idle();
    EXPECT_EQ(bench.board.bus.writes().size(), written);
    EXPECT_EQ(bench.switchedOn(), 1);
    bench.hold.release(reason);
    bench.task.tick();
    EXPECT_EQ(bench.switchedOn(), 2);
    EXPECT_TRUE(bench.muteOpenedLast());
}

/// How many times a cell of the optical mute was loaded open.
// uses-cert: stamp GOLD 6441-B22C-F955-DE7C
std::size_t opticalOpenings(const ReturnBench& bench)
{
    return static_cast<std::size_t>(std::ranges::count_if(
        loadedCells(bench.board.bus), [](const Loaded& loaded) {
            return loaded.word == dsp::kMuteOpen
                && (loaded.cell == kOpticalMute.left
                    || loaded.cell == kOpticalMute.right);
        }));
}

/// Whether the last word written to SPDIF_TX_EN switched it off.
// uses-cert: stamp GOLD 2566-0591-E61C-0E86
bool enableLeftOff(const ReturnBench& bench)
{
    const auto& writes = bench.board.bus.writes();
    const auto last = std::ranges::find_if(writes | std::views::reverse,
        [](const dsp::fakes::BusWrite& write) {
            return write.address == kTxEnableAddress;
        });
    return last != (writes | std::views::reverse).end()
        && std::ranges::equal(last->data, kTxDisabledBytes);
}

/// The radio scene with the optical output on and heard.
// uses-cert: stamp GOLD 967B-559E-74F3-80A0
dsp::mixer::MixScene radioWithOpticalOn()
{
    const auto radio =
        dsp::mixer::factoryScene(dsp::mixer::FactoryScene::Radio);
    auto strip = radio.output(MixerOutput::Toslink);
    strip.power = OutputPower::On;
    strip.mute = MuteState::Passing;
    return radio.withOutput(MixerOutput::Toslink, strip).value();
}

/// Both registers off and the two cells of the mute closed, opened no
/// more than `openings` times.
// uses-cert: stamp GOLD F209-6FEE-3084-7A9D
void expectStillClosed(const ReturnBench& bench, std::size_t openings)
{
    EXPECT_EQ(bench.switchedOn(), 1);
    EXPECT_TRUE(enableLeftOff(bench));
    EXPECT_EQ(bench.powerWords().back() & kTxPowerBit, 0);
    EXPECT_EQ(wordsOf(bench.board.bus, kOpticalMute.left).back(),
              kWordMuted);
    EXPECT_EQ(bench.muteWord(), kWordMuted);
    EXPECT_EQ(opticalOpenings(bench), openings);
}

}  // namespace

/// Off for the whole start-up and in the command that listens: the tick
/// after switches it on, the mute last.
// uses-cert: stamp GOLD CEF8-5B61-17F1-F3B8
TEST(OpticalReturn, AtPowerOnItComesFromATickAfterTheStartUp)
{
    ReturnBench bench;
    bench.seed(OutputPower::On);
    bench.listen();
    EXPECT_EQ(bench.switchedOn(), 0);
    bench.task.tick();
    EXPECT_EQ(bench.switchedOn(), 1);
    EXPECT_TRUE(bench.muteOpenedLast());
}

/// A new download under a hold writes nothing to the transmitter, and
/// nothing at all reaches the bus while the hold lasts.
// uses-cert: stamp GOLD B895-EF5A-3331-3BB6
TEST(OpticalReturn, ADownloadUnderAHoldWaitsForItsRelease)
{
    for (const HoldReason reason : kGivenHolds) {
        expectWaitsFor(reason);
    }
}

// uses-cert: stamp GOLD A1E9-86B2-D6D5-1A30
TEST(OpticalReturn, ADownloadDuringAnUpdateWaitsForItsEnd)
{
    ReturnBench bench;
    bench.lit();
    bench.update.receiving = true;
    bench.download();
    bench.idle();
    EXPECT_EQ(bench.switchedOn(), 1);
    bench.update.receiving = false;
    bench.task.tick();
    EXPECT_EQ(bench.switchedOn(), 2);
}

/// The factory sound wishes it off: it is never switched on.
// uses-cert: stamp GOLD 199E-C261-0C34-C5F9
TEST(OpticalReturn, WithoutAWishItIsNeverSwitchedOn)
{
    ReturnBench bench;
    bench.seed(OutputPower::Off);
    bench.listen();
    bench.download();
    bench.idle();
    EXPECT_EQ(bench.switchedOn(), 0);
}

/// Under a hold the user's "on" is refused and the "off" passes and ends
/// the wish.
// uses-cert: stamp GOLD BB4A-6C6F-7CA6-9428
TEST(OpticalReturn, UnderAHoldOnlyTheUsersOffPasses)
{
    ReturnBench bench;
    bench.lit();
    bench.hold.hold(HoldReason::Standby);
    bench.download();
    const auto on = bench.edit(
        scene::SetOutputPower{MixerOutput::Toslink, OutputPower::On});
    ASSERT_FALSE(on);
    EXPECT_EQ(on.error(), dsp::DspError::HeldStandby);
    ASSERT_TRUE(bench.edit(
        scene::SetOutputPower{MixerOutput::Toslink, OutputPower::Off}));
    bench.hold.release(HoldReason::Standby);
    bench.idle();
    EXPECT_EQ(bench.switchedOn(), 1);
}

/// The mute asked while it waits is the one it comes back with.
// uses-cert: stamp GOLD 2177-B80A-5921-1B46
TEST(OpticalReturn, AMuteAskedWhileItWaitsIsKept)
{
    ReturnBench bench;
    bench.lit();
    bench.hold.hold(HoldReason::Standby);
    bench.download();
    ASSERT_TRUE(bench.edit(
        scene::SetOutputMute{MixerOutput::Toslink, MuteState::Muted}));
    bench.hold.release(HoldReason::Standby);
    bench.task.tick();
    EXPECT_EQ(bench.switchedOn(), 2);
    EXPECT_EQ(bench.muteWord(), kWordMuted);
}

/// A scene recalled while it waits keeps its name.
// uses-cert: stamp GOLD B66B-A4A9-E171-03D4
TEST(OpticalReturn, ASceneRecalledWhileItWaitsKeepsItsName)
{
    ReturnBench bench;
    bench.seed(OutputPower::On);
    bench.task.tick();
    ASSERT_TRUE(bench.served(dsp::mixer::MixCommand{
        dsp::mixer::RecallScene{dsp::mixer::FactoryScene::Radio,
            dsp::mixer::factoryScene(dsp::mixer::FactoryScene::Radio)}}));
    EXPECT_EQ(bench.sound.mixing.scenes.playing().named,
              dsp::mixer::SceneId{dsp::mixer::FactoryScene::Radio});
}

/// A transmitter that does not confirm stays muted, is told, and is asked
/// again only by the next source listened.
// uses-cert: stamp GOLD 91D7-FDB0-F635-08B4
TEST(OpticalReturn, AFailedReadbackIsNotTriedAtEveryTick)
{
    ReturnBench bench;
    bench.board.bus.serve(kTxEnableAddress,
        {kTxDisabledBytes.begin(), kTxDisabledBytes.end()});
    bench.seed(OutputPower::On);
    bench.listen();
    bench.idle();
    EXPECT_EQ(bench.switchedOn(), kTxAttempts);
    EXPECT_EQ(bench.muteWord(), kWordMuted);
    EXPECT_EQ(bench.snapshot.optical(), dsp::mixer::OpticalState::Refused);
    ASSERT_TRUE(bench.served(
        dsp::SetSourceIndex{dsp::SourceIndex::Radio}));
    bench.idle();
    EXPECT_EQ(bench.switchedOn(), 2 * kTxAttempts);
}

/// A source change left half way is settled before the output comes back.
// uses-cert: stamp GOLD BF17-47AC-B074-753F
TEST(OpticalReturn, ASourceLeftHalfWayKeepsItOff)
{
    ReturnBench bench;
    owedWithDeadCell(bench, dsp::MixerInput::Bluetooth);
    ASSERT_FALSE(bench.sound.mixing.scenes.listen(
        dsp::SourceIndex::Bluetooth));
    expectSettledFirst(bench);
}

/// A scene left half way is settled before the output comes back.
// uses-cert: stamp GOLD E29E-645F-11CF-E31A
TEST(OpticalReturn, ASceneLeftHalfWayKeepsItOff)
{
    ReturnBench bench;
    owedWithDeadCell(bench, dsp::MixerInput::Radio);
    ASSERT_FALSE(bench.sound.mixing.scenes.run(dsp::mixer::EditScene{
        {scene::SetInputLevel{dsp::MixerInput::Radio,
                              dsp::mixer::kClosedChannel}}}));
    expectSettledFirst(bench);
}

/// Switched on but not opened, it still waits: after a scene, the next
/// source listened brings it back with its mute open.
// uses-cert: stamp GOLD B4FA-DE5C-0DED-FE40
TEST(OpticalReturn, AFailedOpeningIsStillOwedAfterAScene)
{
    ReturnBench bench;
    bench.seed(OutputPower::On);
    bench.listen();
    bench.board.bus.refuse(
        dsp::test::LoadFault{kOpticalMute.left, dsp::kMuteOpen});
    bench.task.tick();
    ASSERT_EQ(bench.switchedOn(), 1);
    ASSERT_EQ(bench.muteWord(), kWordMuted);
    bench.board.bus.refuse(std::nullopt);
    ASSERT_TRUE(bench.served(dsp::mixer::MixCommand{
        dsp::mixer::RecallScene{dsp::mixer::FactoryScene::Radio,
            dsp::mixer::factoryScene(dsp::mixer::FactoryScene::Radio)}}));
    ASSERT_TRUE(bench.served(
        dsp::SetSourceIndex{dsp::SourceIndex::Radio}));
    bench.task.tick();
    EXPECT_EQ(bench.switchedOn(), 2);
    EXPECT_TRUE(bench.muteOpenedLast());
}

/// A mute edited on an output nobody wishes does not make it wait.
// uses-cert: stamp GOLD 547C-D018-4022-87F4
TEST(OpticalReturn, AMuteEditedWithoutAWishOwesNothing)
{
    ReturnBench bench;
    bench.lit();
    ASSERT_TRUE(bench.edit(
        scene::SetOutputPower{MixerOutput::Toslink, OutputPower::Off}));
    ASSERT_TRUE(bench.edit(
        scene::SetOutputMute{MixerOutput::Toslink, MuteState::Passing}));
    downloadAndWait(bench);
    EXPECT_EQ(bench.switchedOn(), 1);
}

/// Nor does a scene recalled on it, which keeps its name.
// uses-cert: stamp GOLD 8359-88FB-FA4D-76D2
TEST(OpticalReturn, ASceneRecalledWithoutAWishOwesNothing)
{
    ReturnBench bench;
    bench.seed(OutputPower::Off);
    bench.listen();
    ASSERT_TRUE(bench.served(dsp::mixer::MixCommand{
        dsp::mixer::RecallScene{dsp::mixer::FactoryScene::Radio,
            dsp::mixer::factoryScene(dsp::mixer::FactoryScene::Radio)}}));
    EXPECT_EQ(bench.sound.mixing.scenes.playing().named,
              dsp::mixer::SceneId{dsp::mixer::FactoryScene::Radio});
    downloadAndWait(bench);
    EXPECT_EQ(bench.switchedOn(), 0);
}

/// Each download powers the transmitter; the switch lets its pin fall again
/// and leaves the other bits as the program wrote them.
// uses-cert: stamp GOLD D28E-4B08-22DD-E867
TEST(OpticalReturn, EveryDownloadLeavesThePinLow)
{
    ReturnBench bench;
    bench.seed(OutputPower::Off);
    bench.listen();
    bench.download();
    bench.idle();
    const auto words = bench.powerWords();
    ASSERT_FALSE(words.empty());
    EXPECT_NE(words.front() & kTxPowerBit, 0);
    EXPECT_EQ(std::ranges::count_if(words, [](std::uint16_t word) {
        return (word & kTxPowerBit) != 0;
    }), 2);
    EXPECT_EQ(words.back() & kTxPowerBit, 0);
    EXPECT_EQ(words.back() | kTxPowerBit, words.front());
}

/// The wish stored brings both registers on, and the mute opens last.
// uses-cert: stamp GOLD 2E96-A03B-1B28-EF4C
TEST(OpticalReturn, AWishBringsBackThePinAndTheEnable)
{
    ReturnBench bench;
    bench.seed(OutputPower::On);
    bench.listen();
    EXPECT_EQ(bench.powerWords().back() & kTxPowerBit, 0);
    bench.task.tick();
    EXPECT_NE(bench.powerWords().back() & kTxPowerBit, 0);
    EXPECT_EQ(bench.switchedOn(), 1);
    EXPECT_TRUE(bench.muteOpenedLast());
}

/// The user's on while the radio plays: both registers on, the output at
/// the level of the scene and its mute opened last.
// uses-cert: stamp GOLD 08FE-5ED0-1D87-7B65
TEST(OpticalReturn, TheUsersOnGivesTheSoundOfTheScene)
{
    ReturnBench bench;
    bench.seed(OutputPower::Off);
    bench.listen();
    bench.idle();
    ASSERT_TRUE(bench.edit(
        scene::SetOutputPower{MixerOutput::Toslink, OutputPower::On}));
    EXPECT_NE(bench.powerWords().back() & kTxPowerBit, 0);
    EXPECT_EQ(bench.switchedOn(), 1);
    EXPECT_TRUE(bench.muteOpenedLast());
    const auto level = wordsOf(bench.board.bus,
        dsp::mixer::kOutputVolumeCells[1].left);
    ASSERT_FALSE(level.empty());
    EXPECT_EQ(level.back(), dsp::mixer::kShippedUnityWord);
}

/// A scene saved with the optical output muted comes back powered and
/// still silent.
// uses-cert: stamp GOLD C824-B7D1-8BFE-1461
TEST(OpticalReturn, ASavedMuteKeepsItSilentWhenItComesBack)
{
    ReturnBench bench;
    const auto radio =
        dsp::mixer::factoryScene(dsp::mixer::FactoryScene::Radio);
    auto strip = radio.output(MixerOutput::Toslink);
    strip.mute = MuteState::Muted;
    bench.seedScene(radio.withOutput(MixerOutput::Toslink, strip).value(),
                    OutputPower::On);
    bench.listen();
    bench.task.tick();
    EXPECT_NE(bench.powerWords().back() & kTxPowerBit, 0);
    EXPECT_EQ(bench.switchedOn(), 1);
    EXPECT_EQ(bench.muteWord(), kWordMuted);
}

/// Switched off by the user, the optical output stays shut: a mute taken
/// off its strip and a scene that wishes it heard and on reach neither the
/// registers nor the cells of its mute.
// uses-cert: stamp GOLD 47C6-8ED7-0D23-7B12
TEST(OpticalReturn, WhileOffNeitherAnUnmuteNorASceneOpensIt)
{
    ReturnBench bench;
    bench.lit();
    ASSERT_TRUE(bench.edit(
        scene::SetOutputPower{MixerOutput::Toslink, OutputPower::Off}));
    const std::size_t openings = opticalOpenings(bench);
    expectStillClosed(bench, openings);
    ASSERT_TRUE(bench.edit(
        scene::SetOutputMute{MixerOutput::Toslink, MuteState::Muted}));
    ASSERT_TRUE(bench.edit(
        scene::SetOutputMute{MixerOutput::Toslink, MuteState::Passing}));
    expectStillClosed(bench, openings);
    ASSERT_TRUE(bench.served(dsp::mixer::MixCommand{
        dsp::mixer::RecallScene{dsp::mixer::FactoryScene::Radio,
                                radioWithOpticalOn()}}));
    bench.idle();
    expectStillClosed(bench, openings);
}
