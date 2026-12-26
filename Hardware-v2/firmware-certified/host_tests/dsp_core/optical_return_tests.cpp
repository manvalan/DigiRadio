// uses-cert: stamp-file GOLD C299-AAA9-E8B9-BC21
/// @file
/// Host tests of the stored wish of the optical output, over the DSP task
/// and the real switch of the transmitter: it comes back only from a tick
/// of a started program that nothing holds.

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <vector>

#include "dsp/chip_toslink_conditions.hpp"
#include "dsp/factory_presets.hpp"
#include "dsp/factory_scenes.hpp"
#include "dsp/ramped_speaker_level.hpp"
#include "dsp/strip_writer_constants.hpp"
#include "dsp/toslink_enable_register.hpp"
#include "safeload_log.hpp"
#include "strip_test_constants.hpp"
#include "task_bench.hpp"
#include "toslink_test_constants.hpp"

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

/// The cells of the optical mute.
const dsp::StereoCells kOpticalMute = dsp::mixer::kOutputMuteCellsV6[1];

/// The task whose desk switches the real transmitter on the fake chip.
// uses-cert: stamp GOLD D4B0-4754-C2F1-6AB5
struct ReturnBench : TaskBench {
    // uses-cert: stamp GOLD 9E5F-305E-7176-B647
    ReturnBench() { sound.mixing.power.real = &toslink; }

    /// The stored sound, before the task starts.
    // uses-cert: stamp GOLD 7950-EAFA-FCBF-AC0F
    void seed(OutputPower optical)
    {
        sound.mixing.scenes.seed({dsp::mixer::factoryScene(
                dsp::mixer::FactoryScene::Radio), std::nullopt,
            dsp::factoryCurve(dsp::FactoryPreset::Neutral), std::nullopt,
            optical, dsp::SourceIndex::Radio,
            {dsp::SpeakerCorrection::flat(MixerOutput::BtSpeaker),
             dsp::SpeakerCorrection::flat(MixerOutput::Toslink),
             dsp::SpeakerCorrection::flat(MixerOutput::Esp32)}});
    }

    /// Starts the program and listens the radio.
    // uses-cert: stamp GOLD 5368-898C-4407-661C
    void listen()
    {
        task.tick();
        ASSERT_TRUE(served(dsp::SetSourceIndex{dsp::SourceIndex::Radio}));
    }

    /// A wished output that is on.
    // uses-cert: stamp GOLD 3EF1-CD3D-EBE2-6635
    void lit()
    {
        seed(OutputPower::On);
        listen();
        task.tick();
        ASSERT_EQ(switchedOn(), 1);
    }

    /// Downloads the program again, the supply staying on; the reset
    /// leaves the transmitter off.
    // uses-cert: stamp GOLD A15E-68AC-8F05-C84B
    void download()
    {
        ASSERT_TRUE(service.beginMaintenance());
        task.tick();
        service.endMaintenance();
        preload(kTxEnableAddress, 0);
        task.tick();
    }

    /// Ticks while nothing is to happen.
    // uses-cert: stamp GOLD 0EDB-CC86-848C-027D
    void idle()
    {
        for (std::size_t at = 0; at < kTxQuietTicks; ++at) {
            task.tick();
        }
    }

    /// Writes that switched the transmitter on.
    // uses-cert: stamp GOLD E126-055E-CE88-7108
    [[nodiscard]] std::size_t switchedOn() const
    {
        return static_cast<std::size_t>(std::ranges::count_if(
            board.bus.writes(), [](const dsp::fakes::BusWrite& write) {
                return write.address == kTxEnableAddress
                    && std::ranges::equal(write.data, kTxEnabledBytes);
            }));
    }

    /// The last word the optical mute was given.
    // uses-cert: stamp GOLD 6C43-3A22-7BEB-CC89
    [[nodiscard]] std::int32_t muteWord() const
    {
        return wordsOf(board.bus, kOpticalMute.right).back();
    }

    /// Whether the last cell loaded opened the optical mute.
    // uses-cert: stamp GOLD AFC4-4A61-EC3B-C44A
    [[nodiscard]] bool muteOpenedLast() const
    {
        return loadedCells(board.bus).back()
            == Loaded{kOpticalMute.right, dsp::kMuteOpen};
    }

    /// The user's change of one thing of the optical output.
    // uses-cert: stamp GOLD 3E20-570F-9AB0-651A
    std::expected<void, dsp::DspError> edit(scene::SceneChange change)
    {
        return served(dsp::mixer::MixCommand{
            dsp::mixer::EditScene{{std::move(change)}}});
    }

    dsp::RampedSpeakerLevel speaker{controls};
    dsp::mixer::OutputStripWriter outputs{
        {sound.writers.safeload, board.delay, speaker}};
    dsp::ChipToslinkConditions conditions{board.power, parts.probe, update};
    dsp::mixer::ToslinkEnableRegister transmitter{parts.registers};
    dsp::mixer::ToslinkPower toslink{{transmitter, conditions, outputs}};
};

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
