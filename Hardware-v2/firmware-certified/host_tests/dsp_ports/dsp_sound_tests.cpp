// uses-cert: stamp-file GOLD 5E7E-D8ED-5BDF-9A97
/// @file
/// Host tests of the writable sound section, against a published status and
/// against the real DSP task.

#include <gtest/gtest.h>

#include <chrono>
#include <cstddef>
#include <stop_token>
#include <thread>
#include <variant>

#include "sounding_bank.hpp"
#include "api/api_constants.hpp"
#include "dsp/cell_read.hpp"
#include "dsp_ports/audio_control_adapter.hpp"
#include "dsp_ports/dsp_sound.hpp"
#include "dsp_ports_test_constants.hpp"
#include "fixed_source.hpp"
#include "eq_test_constants.hpp"
#include "scripted_dsp.hpp"
#include "shown_profile.hpp"
#include "sound_test_constants.hpp"
#include "task_bench.hpp"
#include "task_thread.hpp"

namespace {

using api::PortFailure;
using dsp_ports::test::kChangedBand;
using dsp_ports::test::runTask;
using dsp_ports::test::ScriptedDsp;

/// The section over a status the test publishes.
// uses-cert: stamp GOLD C199-6506-25E2-F20F
struct SectionBench {
    /// Commands of the section.
    dsp::AudioMailbox mailbox;
    /// Status the section reads.
    dsp::AudioSnapshot snapshot;
    /// The section under test.
    dsp_ports::DspSound sound{mailbox, snapshot};
};

/// The sound of the program with one profile band changed.
// uses-cert: stamp GOLD D5E6-033E-6211-7A98
dsp_ports::SoundView changed(const dsp_ports::SoundView& from)
{
    dsp_ports::SoundView asked = from;
    asked.eq.at(kChangedBand).gainDb = dsp_ports::test::kOtherGainDb;
    return asked;
}

/// The settings of the command the chip saw last.
// uses-cert: stamp GOLD 92CE-59B1-9DAA-0123
dsp::ProfileBands sentBands(ScriptedDsp& chip)
{
    const auto seen = chip.commands();
    return std::get<dsp::ProfileBands>(
        std::get<dsp::ChangeFeature>(seen.back()).change);
}

/// Publishes a running chip that holds the changed band.
// uses-cert: stamp GOLD 5EF6-FBA8-9E22-10FA
void publishChanged(dsp::AudioSnapshot& snapshot)
{
    dsp::DspSnapshot status{.state = dsp::DspState::Running};
    status.sound.eq.at(kChangedBand) = *dsp::EqBandSetting::make(
        dsp_ports::test::kShownBands[kChangedBand].centerHz,
        dsp_ports::test::kShownBands[kChangedBand].q,
        dsp_ports::test::kOtherGainDb);
    snapshot.publish(status);
}

/// The adapter over the real task on a fake chip.
// uses-cert: stamp GOLD F806-F8D9-9BC7-6F56
struct LiveBench : dsp::test::TaskBench {
    /// Sound section over the task.
    dsp_ports::DspSound section{mailbox, snapshot};
    /// The source chosen.
    dsp_ports::test::FixedSource source;
    /// The adapter of the app.
    dsp_ports::AudioControlAdapter adapter{
        mailbox, snapshot, section, source};
};

/// Applies the profile while the task runs.
// uses-cert: stamp GOLD F40C-ABD9-C57A-267D
std::expected<void, PortFailure> appliedLive(
    LiveBench& bench, const api::AudioProfileView& profile)
{
    std::jthread dspTask{runTask, std::ref(bench.task)};
    return bench.adapter.apply(profile);
}

/// The profile shown, with one band changed.
// uses-cert: stamp GOLD 262A-4F7C-3514-65F9
api::AudioProfileView changedProfile(LiveBench& bench)
{
    api::AudioProfileView profile = bench.adapter.profile().value();
    profile.eq.at(kChangedBand).gainDb = dsp_ports::test::kOtherGainDb;
    return profile;
}

}  // namespace

/// With nothing wanted the app sees the sound of the program, and sending it
/// back commands nothing.
// uses-cert: stamp GOLD BF1C-F1B1-C7B2-AF6B
TEST(DspSound, TheShippedSoundNeedsNoCommand)
{
    SectionBench bench;
    const auto shown = bench.sound.current().value();
    EXPECT_EQ(shown.eq.at(kChangedBand).gainDb,
              dsp_ports::test::kShownBands[kChangedBand].gainDb);
    EXPECT_TRUE(bench.sound.apply(shown));
    EXPECT_FALSE(bench.mailbox.takeNext());
}

/// A changed band is sent as custom, the others as the program's.
// uses-cert: stamp GOLD AE0B-0303-2E91-1965
TEST(DspSound, SendsOnlyTheChangedBandAsCustom)
{
    SectionBench bench;
    ScriptedDsp chip{bench.mailbox};
    ASSERT_TRUE(bench.sound.apply(changed(*bench.sound.current())));
    const dsp::ProfileBands bands = sentBands(chip);
    const std::size_t slot = kChangedBand - dsp::kEqFirstProfileStage;
    for (std::size_t i = 0; i < bands.stages.size(); ++i) {
        EXPECT_EQ(bands.stages.at(i).has_value(), i == slot) << i;
    }
    EXPECT_EQ(bands.stages.at(slot)->gainDb(), dsp_ports::test::kOtherGainDb);
}

/// The high pass, the enhancements and a gain out of the EQ's range are
/// refused before any command.
// uses-cert: stamp GOLD 3AFE-F1B3-D044-B35F
TEST(DspSound, RefusesWhatCannotBeMade)
{
    SectionBench bench;
    const auto own = bench.sound.current().value();
    auto highPass = own;
    highPass.eq.front().centerHz = dsp_ports::test::kOtherCenterHz;
    auto levels = own;
    levels.enhancements.bassLevel = dsp_ports::test::kSomeLevel;
    auto tooLoud = own;
    tooLoud.eq.at(kChangedBand).gainDb = dsp_ports::test::kTooLoudDb;
    for (const auto& asked : {highPass, levels, tooLoud}) {
        const auto done = bench.sound.apply(asked);
        ASSERT_FALSE(done);
        EXPECT_EQ(done.error(), PortFailure::Rejected);
    }
    EXPECT_FALSE(bench.mailbox.takeNext());
}

/// Loading and crossing the bands takes the board longer than the bench
/// says: an answer after 550 ms is still in time.
// uses-cert: stamp GOLD 5404-F50C-016D-A72E
TEST(DspSound, AProfileWithNewBandsAnswersInTime)
{
    SectionBench bench;
    ScriptedDsp chip{bench.mailbox, dsp_ports::test::Outcome(),
                     dsp_ports::test::kSlowBandsAnswer};
    EXPECT_TRUE(bench.sound.apply(changed(*bench.sound.current())));
}

/// The failure of the command reaches the app.
// uses-cert: stamp GOLD 18B4-0725-6103-6E95
TEST(DspSound, PassesOnTheFailureOfTheCommand)
{
    SectionBench bench;
    ScriptedDsp chip{bench.mailbox,
                     std::unexpected(dsp::DspError::ReadbackMismatch)};
    const auto done = bench.sound.apply(changed(*bench.sound.current()));
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), PortFailure::Rejected);
}

/// The command was taken and answers after the wait: the published sound
/// says it is in force.
// uses-cert: stamp GOLD 6FF1-D9A6-D86E-930B
TEST(DspSound, ALateCommandWhoseBandsAreInForceSucceeds)
{
    SectionBench bench;
    const auto asked = changed(*bench.sound.current());
    ScriptedDsp chip{bench.mailbox, dsp_ports::test::Outcome(),
        dsp_ports::test::kPastCurveWait,
        [&bench] { publishChanged(bench.snapshot); }};
    EXPECT_TRUE(bench.sound.apply(asked));
}

/// A late command that fails leaves the old bands published.
// uses-cert: stamp GOLD 4547-2F52-D600-6892
TEST(DspSound, ALateCommandWhoseBandsAreNotInForceTimesOut)
{
    SectionBench bench;
    ScriptedDsp chip{bench.mailbox,
        std::unexpected(dsp::DspError::ReadbackMismatch),
        dsp_ports::test::kPastCurveWait};
    const auto done = bench.sound.apply(changed(*bench.sound.current()));
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), PortFailure::Timeout);
}

/// The applied band reaches the chip, shows in the profile and can be taken
/// back.
// uses-cert: stamp GOLD C0B2-072B-CA8A-FFCE
TEST(DspSoundEndToEnd, AppliesShowsAndRestoresABand)
{
    LiveBench bench;
    bench.task.tick();
    const auto before = bench.adapter.profile().value();
    ASSERT_TRUE(appliedLive(bench, changedProfile(bench)));
    const auto shown = bench.adapter.profile().value();
    EXPECT_EQ(shown.eq.at(kChangedBand).gainDb, dsp_ports::test::kOtherGainDb);
    EXPECT_TRUE(bench.sound.features.desired().eq.at(kChangedBand));
    ASSERT_TRUE(appliedLive(bench, before));
    EXPECT_FALSE(bench.sound.features.desired().eq.at(kChangedBand));
    EXPECT_EQ(dsp::test::heard(bench.board.bus, bench.sound.banks,
                               kChangedBand),
              dsp::test::flat(kChangedBand));
}

/// The whole apply answers within the reply time of the port.
// uses-cert: stamp GOLD B8BE-EFD5-C137-C05E
TEST(DspSoundEndToEnd, AnswersInTimeEvenWithoutATask)
{
    LiveBench bench;
    bench.task.tick();
    const auto profile = changedProfile(bench);
    const auto start = std::chrono::steady_clock::now();
    EXPECT_EQ(bench.adapter.apply(profile).error(), PortFailure::Timeout);
    EXPECT_LT(std::chrono::steady_clock::now() - start,
              std::chrono::milliseconds{api::kPortReplyTimeoutMs});
}

/// A bus failure while writing leaves the profile as it was.
// uses-cert: stamp GOLD A994-4B26-C794-16C2
TEST(DspSoundEndToEnd, AFailedWriteChangesNothing)
{
    LiveBench bench;
    bench.task.tick();
    const auto before = bench.adapter.profile().value();
    const auto wanted = changedProfile(bench);
    bench.board.bus.corrupt(dsp::v6::kEqBBase.at(kChangedBand));
    EXPECT_EQ(appliedLive(bench, wanted).error(), PortFailure::Rejected);
    EXPECT_EQ(bench.adapter.profile()->eq.at(kChangedBand).gainDb,
              before.eq.at(kChangedBand).gainDb);
}

/// Without the supply no EQ command is sent.
// uses-cert: stamp GOLD 705C-9FB7-7D50-C802
TEST(DspSoundEndToEnd, SendsNothingWithoutSupply)
{
    LiveBench bench;
    api::AudioProfileView profile = dsp_ports::test::shownProfile();
    profile.eq.at(kChangedBand).gainDb = dsp_ports::test::kOtherGainDb;
    EXPECT_EQ(bench.adapter.apply(profile).error(), PortFailure::AnalogOff);
    EXPECT_FALSE(bench.mailbox.takeNext());
}

/// The levels shown are those of the chip: with them a band can be changed,
/// and another level is refused.
// uses-cert: stamp GOLD 23A3-21DB-6EFF-A63B
TEST(DspSoundEndToEnd, ChangesABandUnderTheLevelsOfTheChip)
{
    LiveBench bench;
    bench.preload(dsp::test::kSpreadCell, dsp::test::kSpreadHalfWord);
    bench.preload(dsp::test::kBypassSpreadCell, 1);
    bench.task.tick();
    auto wanted = changedProfile(bench);
    EXPECT_EQ(wanted.enhancements.stereoLevel, dsp::test::kLevelHalf);
    ASSERT_TRUE(appliedLive(bench, wanted));
    EXPECT_TRUE(bench.sound.features.desired().eq.at(kChangedBand));
    wanted.enhancements.stereoLevel = dsp::test::kLevelFull;
    EXPECT_EQ(bench.adapter.apply(wanted).error(), PortFailure::Rejected);
}
