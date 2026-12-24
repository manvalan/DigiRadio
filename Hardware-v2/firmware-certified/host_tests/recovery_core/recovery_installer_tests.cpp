// uses-cert: stamp-file GOLD 469A-553C-A216-523F
/// @file
/// Host tests of the installer of the recovery image, one move at a time.

#include <optional>
#include <vector>

#include <gtest/gtest.h>

#include "installer_fakes.hpp"
#include "recovery/recovery_installer.hpp"

namespace {

using namespace recovery_test;
using recovery::InstallRefusal;
using recovery::InstallStage;
using recovery::RecoveryInstaller;

/// Makes this many moves, all accepted.
// uses-cert: stamp GOLD ED04-001E-D46E-89A8
void tick(RecoveryInstaller& installer, std::size_t count)
{
    for (std::size_t made = 0; made < count; ++made) {
        ASSERT_TRUE(installer.tick().has_value()) << made;
    }
}

/// Moves until the installation is done or refused, and says which refusal.
// uses-cert: stamp GOLD 65D0-5BB8-B365-CD77
std::optional<InstallRefusal> run(RecoveryInstaller& installer)
{
    for (std::size_t made = 0; made < kTickLimit; ++made) {
        const auto moved = installer.tick();
        if (!moved) {
            return moved.error();
        }
        if (*moved == InstallStage::Done) {
            return std::nullopt;
        }
    }
    ADD_FAILURE() << "no end";
    return std::nullopt;
}

/// A radio and the entry that offers the published image.
// uses-cert: stamp GOLD CC55-9B7E-44ED-066B
struct Bench {
    Radio radio;
    recovery::RecoveryEntry entry = entryOf(radio.source.published);

    /// A fresh installer, as after a restart.
    // uses-cert: stamp GOLD FB9F-912E-91A5-EE4E
    RecoveryInstaller installer() { return {radio.ports(), entry}; }

    /// Runs a fresh installer to its end.
    // uses-cert: stamp GOLD 0F60-8A57-5E43-F6B9
    std::optional<InstallRefusal> restart()
    {
        auto fresh = installer();
        return run(fresh);
    }

    // uses-cert: stamp GOLD 4AB5-D3AA-5080-5A54
    InstallStage recordedStage() const { return radio.record.kept->stage; }

    // uses-cert: stamp GOLD F17E-357B-4713-8891
    std::uint8_t tries() const
    {
        return radio.record.kept->attempts.value();
    }
};

// uses-cert: stamp GOLD 115E-31B8-B4B8-C990
TEST(RecoveryInstaller, GoesThroughEveryStageOneMoveAtATime)
{
    Bench bench;
    auto installer = bench.installer();
    const std::vector<InstallStage> expected = {
        InstallStage::Fetching, InstallStage::Verified,
        InstallStage::Erasing,  InstallStage::Erasing,
        InstallStage::Erasing,  InstallStage::Writing,
        InstallStage::Writing,  InstallStage::Writing,
        InstallStage::Sealing,  InstallStage::Checking,
        InstallStage::Recording, InstallStage::Done};
    std::vector<InstallStage> seen;
    while (seen.size() < expected.size()) {
        const std::size_t before = bench.radio.flash.log().size();
        seen.push_back(installer.tick().value());
        EXPECT_LE(bench.radio.flash.log().size(), before + 1);
        EXPECT_EQ(installer.stage(), seen.back());
    }

    EXPECT_EQ(seen, expected);
}

// uses-cert: stamp GOLD B937-5187-DDA6-CD6A
TEST(RecoveryInstaller, LeavesTheImageInTheSlotAndSaysSo)
{
    Bench bench;

    EXPECT_EQ(bench.restart(), std::nullopt);

    EXPECT_TRUE(bench.radio.flash.holds(bench.radio.source.published));
    EXPECT_EQ(bench.recordedStage(), InstallStage::Done);
    EXPECT_EQ(bench.tries(), 1);
    EXPECT_TRUE(bench.radio.source.buffer.empty());
}

// uses-cert: stamp GOLD FCE8-1DBA-DE9E-FFF7
TEST(RecoveryInstaller, FinishesAfterACutAtAnyMove)
{
    for (std::size_t cut = 0; cut <= kInstallTicks; ++cut) {
        Bench bench;
        auto first = bench.installer();
        tick(first, cut);

        const auto end = bench.restart();

        EXPECT_TRUE(!end || end == InstallRefusal::AlreadyInstalled) << cut;
        EXPECT_TRUE(
            bench.radio.flash.holds(bench.radio.source.published)) << cut;
        EXPECT_EQ(bench.recordedStage(), InstallStage::Done) << cut;
    }
}

// uses-cert: stamp GOLD 8E31-13CF-DAB7-314D
TEST(RecoveryInstaller, ReadsTheSlotEmptyAfterACutInTheWindow)
{
    for (std::size_t cut = kTicksBeforeErase + 1; cut < kTicksUntilSealed;
         ++cut) {
        Bench bench;
        auto first = bench.installer();
        tick(first, cut);

        EXPECT_EQ(bench.radio.flash.describe(), boot::SlotContent::Empty)
            << cut;
    }
}

// uses-cert: stamp GOLD EA30-0E10-2300-7293
TEST(RecoveryInstaller, DoesNotWriteAgainASlotThatIsAlreadyRight)
{
    for (const std::size_t cut : {kTicksUntilSealed, kTicksUntilChecked}) {
        Bench bench;
        auto first = bench.installer();
        tick(first, cut);
        const std::size_t written = bench.radio.flash.log().size();

        EXPECT_EQ(bench.restart(), InstallRefusal::AlreadyInstalled) << cut;

        EXPECT_EQ(bench.radio.flash.log().size(), written) << cut;
        EXPECT_EQ(bench.recordedStage(), InstallStage::Done) << cut;
        EXPECT_EQ(bench.tries(), 1) << cut;
    }
}

// uses-cert: stamp GOLD DBC2-8C63-1E97-6CBE
TEST(RecoveryInstaller, WritesNothingOnceDone)
{
    Bench bench;
    ASSERT_EQ(bench.restart(), std::nullopt);
    const std::size_t written = bench.radio.flash.log().size();
    const std::size_t saved = bench.radio.record.saves;

    EXPECT_EQ(bench.restart(), InstallRefusal::AlreadyInstalled);

    EXPECT_EQ(bench.radio.flash.log().size(), written);
    EXPECT_EQ(bench.radio.record.saves, saved);
    EXPECT_EQ(bench.radio.source.fetches, 1U);
}

// uses-cert: stamp GOLD F18C-1196-ADAC-3867
TEST(RecoveryInstaller, RecordsASlotThatHoldsTheImageWithoutWritingIt)
{
    Bench bench;
    bench.radio.flash = FakeSlotFlash(bench.radio.source.published);
    auto installer = bench.installer();

    const auto moved = installer.tick();

    ASSERT_FALSE(moved.has_value());
    EXPECT_EQ(moved.error(), InstallRefusal::AlreadyInstalled);
    EXPECT_EQ(installer.stage(), InstallStage::Done);
    EXPECT_TRUE(bench.radio.flash.log().empty());
    EXPECT_EQ(bench.recordedStage(), InstallStage::Done);
}

// uses-cert: stamp GOLD 1057-8588-38BF-3B52
TEST(RecoveryInstaller, FailsAfterThreeTriesAndMakesNoFourth)
{
    Bench bench;
    bench.radio.flash.breakDown();
    for (std::uint8_t made = 1; made <= kAllAttempts; ++made) {
        EXPECT_EQ(bench.restart(), InstallRefusal::Flash);
        EXPECT_EQ(bench.tries(), made);
    }
    EXPECT_EQ(bench.recordedStage(), InstallStage::Failed);
    const std::size_t written = bench.radio.flash.log().size();
    auto installer = bench.installer();

    const auto fourth = installer.tick();

    ASSERT_FALSE(fourth.has_value());
    EXPECT_EQ(fourth.error(), InstallRefusal::AttemptsExhausted);
    EXPECT_EQ(installer.stage(), InstallStage::Failed);
    EXPECT_EQ(bench.radio.flash.log().size(), written);
}

// uses-cert: stamp GOLD 783D-5E5D-6AAB-3042
TEST(RecoveryInstaller, CountsTheTriesCutByAPowerLoss)
{
    Bench bench;
    for (std::uint8_t made = 0; made < kAllAttempts; ++made) {
        auto installer = bench.installer();
        tick(installer, kTicksBeforeErase + 1);
    }
    const std::size_t written = bench.radio.flash.log().size();

    EXPECT_EQ(bench.restart(), InstallRefusal::AttemptsExhausted);

    const Operation emptied = {Move::Erase, kNoBytes, kSector};
    EXPECT_EQ(bench.radio.flash.log().size(), written + 1);
    EXPECT_EQ(bench.radio.flash.log().back(), emptied);
    EXPECT_EQ(bench.recordedStage(), InstallStage::Failed);
}

// uses-cert: stamp GOLD F20B-17E8-7CC3-DFAA
TEST(RecoveryInstaller, GivesANewDigestThreeNewTries)
{
    Bench bench;
    bench.radio.record.kept =
        recordOf(bench.entry.fileDigest(), kAllAttempts, InstallStage::Failed);
    bench.radio.source.published = oldRecoveryImage();
    bench.radio.source.published[kBodyByte] = kErased;
    seal(bench.radio.source.published);
    bench.entry = entryOf(bench.radio.source.published);

    EXPECT_EQ(bench.restart(), std::nullopt);

    EXPECT_EQ(bench.tries(), 1);
    EXPECT_TRUE(bench.radio.flash.holds(bench.radio.source.published));
}

// uses-cert: stamp GOLD C75C-332D-F134-86B6
TEST(RecoveryInstaller, NeverSaysDoneForASlotThatReadsBackWrong)
{
    Bench bench;
    auto installer = bench.installer();
    tick(installer, kTicksUntilSealed);
    bench.radio.flash.corrupt(kChunk);

    const auto checked = installer.tick();

    ASSERT_FALSE(checked.has_value());
    EXPECT_EQ(checked.error(), InstallRefusal::Digest);
    EXPECT_EQ(installer.stage(), InstallStage::Idle);
    EXPECT_EQ(bench.recordedStage(), InstallStage::Erasing);
    EXPECT_TRUE(bench.radio.source.buffer.empty());
}

// uses-cert: stamp GOLD F1F4-A51C-09F5-BA83
TEST(RecoveryInstaller, LeavesFlashAndRecordAloneWhenTheDownloadFails)
{
    Bench bench;
    bench.radio.source.offline = true;

    EXPECT_EQ(bench.restart(), InstallRefusal::Download);

    EXPECT_TRUE(bench.radio.flash.log().empty());
    EXPECT_FALSE(bench.radio.record.kept.has_value());
}

// uses-cert: stamp GOLD 4903-2CD9-0715-DAB0
TEST(RecoveryInstaller, LeavesFlashAloneWhenTheBytesAreNotTheImage)
{
    Bench bench;
    bench.radio.source.published[kBodyByte] = kErased;

    EXPECT_EQ(bench.restart(), InstallRefusal::Digest);

    EXPECT_TRUE(bench.radio.flash.log().empty());
    EXPECT_FALSE(bench.radio.record.kept.has_value());
    EXPECT_TRUE(bench.radio.source.buffer.empty());
}

// uses-cert: stamp GOLD 15C9-6B26-AB83-DAAC
TEST(RecoveryInstaller, AsksTheBoardAgainBeforeErasing)
{
    Bench bench;
    auto installer = bench.installer();
    tick(installer, kTicksBeforeErase - 1);
    bench.radio.facts.now.analog = recovery::AnalogSection::On;

    const auto committed = installer.tick();

    ASSERT_FALSE(committed.has_value());
    EXPECT_EQ(committed.error(), InstallRefusal::AudioOn);
    EXPECT_TRUE(bench.radio.flash.log().empty());
    EXPECT_TRUE(bench.radio.source.buffer.empty());
    bench.radio.facts.now.analog = recovery::AnalogSection::Off;
    EXPECT_EQ(run(installer), std::nullopt);
}

// uses-cert: stamp GOLD 1B62-AD40-EB63-BCAB
TEST(RecoveryInstaller, ReadsNothingWhileTheBoardRefuses)
{
    Bench bench;
    bench.radio.facts.now.running = recovery::ImageTrust::OnTrial;

    EXPECT_EQ(bench.restart(), InstallRefusal::NotConfirmed);

    EXPECT_EQ(bench.radio.source.fetches, 0U);
    EXPECT_TRUE(bench.radio.flash.log().empty());
}

// uses-cert: stamp GOLD 17CC-7EB9-677D-E85B
TEST(RecoveryInstaller, NeverWritesASlotWithAProductionImage)
{
    Bench bench;
    bench.radio.slots.forced = boot::SlotContent::Production;

    EXPECT_EQ(bench.restart(), InstallRefusal::TargetProduction);

    EXPECT_EQ(bench.radio.source.fetches, 0U);
    EXPECT_TRUE(bench.radio.flash.log().empty());
}

// uses-cert: stamp GOLD F5C3-A8AE-9C59-C2AC
TEST(RecoveryInstaller, ErasesNothingWhenTheTryCannotBeRecorded)
{
    Bench bench;
    bench.radio.record.broken = true;

    EXPECT_EQ(bench.restart(), InstallRefusal::Record);

    EXPECT_TRUE(bench.radio.flash.log().empty());
}

// uses-cert: stamp GOLD 122D-D9B0-CF68-B774
TEST(RecoveryInstaller, RecordsTheEndAgainAfterARecordThatFailed)
{
    Bench bench;
    auto installer = bench.installer();
    tick(installer, kTicksUntilChecked);
    bench.radio.record.broken = true;
    const auto ended = installer.tick();
    ASSERT_FALSE(ended.has_value());
    EXPECT_EQ(ended.error(), InstallRefusal::Record);
    bench.radio.record.broken = false;

    EXPECT_EQ(bench.restart(), InstallRefusal::AlreadyInstalled);

    EXPECT_EQ(bench.recordedStage(), InstallStage::Done);
}

// uses-cert: stamp GOLD 71E4-B74E-37C6-238F
TEST(RecoveryInstaller, ReadsTheSlotEmptyAfterEveryFailedReadBack)
{
    Bench bench;
    for (std::uint8_t made = 1; made <= kAllAttempts; ++made) {
        auto installer = bench.installer();
        tick(installer, kTicksUntilSealed);
        bench.radio.flash.corrupt(kChunk);

        ASSERT_FALSE(installer.tick().has_value());

        EXPECT_EQ(bench.radio.flash.describe(), boot::SlotContent::Empty)
            << static_cast<int>(made);
        EXPECT_EQ(bench.tries(), made);
    }
    EXPECT_EQ(bench.recordedStage(), InstallStage::Failed);
}

// uses-cert: stamp GOLD B143-730F-38DA-2366
TEST(RecoveryInstaller, ErasesTheFirstSectorOfAnImageThatReadsBackWrong)
{
    Bench bench;
    auto installer = bench.installer();
    tick(installer, kTicksUntilSealed);
    bench.radio.flash.report(otherDigest());

    ASSERT_FALSE(installer.tick().has_value());

    const Operation last = {Move::Erase, kNoBytes, kSector};
    EXPECT_EQ(bench.radio.flash.log().back(), last);
    EXPECT_EQ(bench.radio.flash.describe(), boot::SlotContent::Empty);
}

// uses-cert: stamp GOLD 496C-9BAD-17E2-63C2
TEST(RecoveryInstaller, ReadsTheSlotEmptyAfterAFirstSectorThatFailed)
{
    Bench bench;
    auto installer = bench.installer();
    tick(installer, kTicksUntilSealed - 1);
    bench.radio.flash.breakDown();

    ASSERT_FALSE(installer.tick().has_value());

    EXPECT_EQ(bench.radio.flash.describe(), boot::SlotContent::Empty);
}

// uses-cert: stamp GOLD 0F98-F487-9427-75FC
TEST(RecoveryInstaller, WaitsHalfAnHourAfterAFailedDownload)
{
    Bench bench;
    bench.radio.source.offline = true;
    auto installer = bench.installer();
    EXPECT_EQ(run(installer), InstallRefusal::Download);
    bench.radio.source.offline = false;
    bench.radio.clock.at = bench.radio.clock.at + kHalfHour - kOneMilli;

    EXPECT_EQ(run(installer), InstallRefusal::RetryLater);

    EXPECT_EQ(installer.stage(), InstallStage::Idle);
    EXPECT_EQ(bench.radio.source.fetches, 1U);
    bench.radio.clock.at = bench.radio.clock.at + kOneMilli;
    EXPECT_EQ(run(installer), std::nullopt);
    EXPECT_EQ(bench.radio.source.fetches, 2U);
    EXPECT_EQ(bench.tries(), 1);
}

// uses-cert: stamp GOLD BFB8-6864-C683-531C
TEST(RecoveryInstaller, WaitsAlsoAfterAWrongImage)
{
    Bench bench;
    bench.radio.source.published[kBodyByte] = kErased;
    auto installer = bench.installer();
    EXPECT_EQ(run(installer), InstallRefusal::Digest);

    EXPECT_EQ(run(installer), InstallRefusal::RetryLater);

    EXPECT_EQ(bench.radio.source.fetches, 1U);
    EXPECT_FALSE(bench.radio.record.kept.has_value());
    bench.radio.clock.at = bench.radio.clock.at + kHalfHour;
    EXPECT_EQ(run(installer), InstallRefusal::Digest);
    EXPECT_EQ(bench.radio.source.fetches, 2U);
}

}  // namespace
