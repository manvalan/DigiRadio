// uses-cert: stamp-file GOLD CC13-C5B6-A1E7-E0B7
/// @file
/// Host tests of the writable sound section, against a published status and
/// against the real DSP task.

#include <gtest/gtest.h>

#include <chrono>
#include <cstddef>
#include <stop_token>
#include <thread>
#include <variant>

#include "api/api_constants.hpp"
#include "dsp/cell_read.hpp"
#include "dsp_ports/audio_control_adapter.hpp"
#include "dsp_ports/dsp_sound.hpp"
#include "dsp_ports_test_constants.hpp"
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
// uses-cert: stamp GOLD FD74-B4DD-8088-7776
struct SectionBench {
    /// Commands of the section.
    dsp::AudioMailbox mailbox;
    /// Status the section reads.
    dsp::AudioSnapshot snapshot;
    /// The section under test.
    dsp_ports::DspSound sound{mailbox, snapshot};
};

/// The sound of the program with one profile band changed.
// uses-cert: stamp GOLD E8A9-38F1-94EB-147D
dsp_ports::SoundView changed(const dsp_ports::SoundView& from)
{
    dsp_ports::SoundView asked = from;
    asked.eq.at(kChangedBand).gainDb = dsp_ports::test::kOtherGainDb;
    return asked;
}

/// The settings of the command the chip saw last.
// uses-cert: stamp GOLD A82F-54CD-1526-02D9
dsp::ProfileBands sentBands(ScriptedDsp& chip)
{
    const auto seen = chip.commands();
    return std::get<dsp::ProfileBands>(
        std::get<dsp::ChangeFeature>(seen.back()).change);
}

/// The adapter over the real task on a fake chip.
// uses-cert: stamp GOLD CE1F-C5EC-09F9-53B6
struct LiveBench : dsp::test::TaskBench {
    /// Sound section over the task.
    dsp_ports::DspSound section{mailbox, snapshot};
    /// The adapter of the app.
    dsp_ports::AudioControlAdapter adapter{mailbox, snapshot, section};
};

/// Applies the profile while the task runs.
// uses-cert: stamp GOLD 4AA1-E797-77D8-9626
std::expected<void, PortFailure> appliedLive(
    LiveBench& bench, const api::AudioProfileView& profile)
{
    std::jthread dspTask{runTask, std::ref(bench.task)};
    return bench.adapter.apply(profile);
}

/// The profile shown, with one band changed.
// uses-cert: stamp GOLD 45F0-DA99-C4EB-27A4
api::AudioProfileView changedProfile(LiveBench& bench)
{
    api::AudioProfileView profile = bench.adapter.profile().value();
    profile.eq.at(kChangedBand).gainDb = dsp_ports::test::kOtherGainDb;
    return profile;
}

}  // namespace

/// With nothing wanted the app sees the sound of the program, and sending it
/// back commands nothing.
// uses-cert: stamp GOLD 15FE-090D-4FDC-B43D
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
// uses-cert: stamp GOLD 6F72-A831-873B-9D31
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
// uses-cert: stamp GOLD 56B2-A9C5-85F9-4B9E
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

/// The failure of the command reaches the app.
// uses-cert: stamp GOLD 919F-CE7D-ED70-14DC
TEST(DspSound, PassesOnTheFailureOfTheCommand)
{
    SectionBench bench;
    ScriptedDsp chip{bench.mailbox,
                     std::unexpected(dsp::DspError::ReadbackMismatch)};
    const auto done = bench.sound.apply(changed(*bench.sound.current()));
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), PortFailure::Rejected);
}

/// The applied band reaches the chip, shows in the profile and can be taken
/// back.
// uses-cert: stamp GOLD 8CBF-FBCD-E9EC-D348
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
    EXPECT_EQ(dsp::readCellWord(bench.board.bus,
                                dsp::test::kEqBases.at(kChangedBand)),
              static_cast<std::int32_t>(
                  dsp::test::kEqShipped.at(kChangedBand).front()));
}

/// The whole apply answers within the reply time of the port.
// uses-cert: stamp GOLD 4333-3F1E-5704-DBD5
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
// uses-cert: stamp GOLD 0654-8464-1990-CB58
TEST(DspSoundEndToEnd, AFailedWriteChangesNothing)
{
    LiveBench bench;
    bench.task.tick();
    const auto before = bench.adapter.profile().value();
    const auto wanted = changedProfile(bench);
    bench.board.bus.corrupt(dsp::test::kEqBases.at(kChangedBand));
    EXPECT_EQ(appliedLive(bench, wanted).error(), PortFailure::Rejected);
    EXPECT_EQ(bench.adapter.profile()->eq.at(kChangedBand).gainDb,
              before.eq.at(kChangedBand).gainDb);
}

/// Without the supply no EQ command is sent.
// uses-cert: stamp GOLD 9313-0B75-2C4E-EB79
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
// uses-cert: stamp GOLD 01FA-FFC9-7823-D328
TEST(DspSoundEndToEnd, ChangesABandUnderTheLevelsOfTheChip)
{
    LiveBench bench;
    bench.preload(dsp::test::kSpreadCell, dsp::test::kSpreadHalfWord);
    bench.task.tick();
    auto wanted = changedProfile(bench);
    EXPECT_EQ(wanted.enhancements.stereoLevel, dsp::test::kLevelHalf);
    ASSERT_TRUE(appliedLive(bench, wanted));
    EXPECT_TRUE(bench.sound.features.desired().eq.at(kChangedBand));
    wanted.enhancements.stereoLevel = dsp::test::kLevelFull;
    EXPECT_EQ(bench.adapter.apply(wanted).error(), PortFailure::Rejected);
}
