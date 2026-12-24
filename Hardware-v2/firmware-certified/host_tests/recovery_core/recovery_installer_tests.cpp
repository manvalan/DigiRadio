// uses-cert: stamp-file GOLD B950-2F4D-B212-2B13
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
// uses-cert: stamp GOLD F1E1-89D2-4C9C-781B
void tick(RecoveryInstaller& installer, std::size_t count)
{
    for (std::size_t made = 0; made < count; ++made) {
        ASSERT_TRUE(installer.tick().has_value()) << made;
    }
}

/// Moves until the installation is done or refused, and says which refusal.
// uses-cert: stamp GOLD AF59-83B3-8ADB-E9B1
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
// uses-cert: stamp GOLD 3120-45A3-BABB-3486
struct Bench {
    Radio radio;
    recovery::RecoveryEntry entry = entryOf(radio.source.published);

    /// A fresh installer, as after a restart, which empties the RAM.
    // uses-cert: stamp GOLD DF5C-190C-442F-9A53
    RecoveryInstaller installer()
    {
        radio.backup.discard();
        radio.arbiter.release(boot::SafeSlotUse::Rewrite);
        return {radio.ports(), entry};
    }

    /// Runs a fresh installer to its end.
    // uses-cert: stamp GOLD FF8C-F342-9C3B-1E4F
    std::optional<InstallRefusal> restart()
    {
        auto fresh = installer();
        return run(fresh);
    }

    // uses-cert: stamp GOLD D444-5052-A493-50A7
    InstallStage recordedStage() const { return radio.record.kept->stage; }

    // uses-cert: stamp GOLD D41D-FCF2-7C85-E810
    std::uint8_t tries() const
    {
        return radio.record.kept->attempts.value();
    }
};

// uses-cert: stamp GOLD D890-6789-3585-8DB8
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

// uses-cert: stamp GOLD 9DEB-7A27-C79E-9984
TEST(RecoveryInstaller, LeavesTheImageInTheSlotAndSaysSo)
{
    Bench bench;

    EXPECT_EQ(bench.restart(), std::nullopt);

    EXPECT_TRUE(bench.radio.flash.holds(bench.radio.source.published));
    EXPECT_EQ(bench.recordedStage(), InstallStage::Done);
    EXPECT_EQ(bench.tries(), 1);
    EXPECT_TRUE(bench.radio.source.buffer.empty());
}

// uses-cert: stamp GOLD F900-22F7-1597-397C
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

// uses-cert: stamp GOLD 6FB9-0B08-9BCA-96C0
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

// uses-cert: stamp GOLD AC80-00B6-8A39-5AE4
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

// uses-cert: stamp GOLD 0171-E213-62B8-078A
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

// uses-cert: stamp GOLD 264A-6FA8-A125-B82B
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

// uses-cert: stamp GOLD D5F6-C834-2592-5363
TEST(RecoveryInstaller, GoesOnAfterThreeTriesCutOverAnErasedSlot)
{
    Bench bench;
    for (std::uint8_t made = 0; made < kAllAttempts; ++made) {
        auto installer = bench.installer();
        tick(installer, kTicksBeforeErase + 1);
    }

    EXPECT_EQ(bench.restart(), std::nullopt);

    EXPECT_EQ(bench.tries(), kAllAttempts);
    EXPECT_TRUE(bench.radio.flash.holds(bench.radio.source.published));
}

// uses-cert: stamp GOLD 035F-5462-5142-9B8E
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

// uses-cert: stamp GOLD 5DC3-9FB4-F886-DDA3
TEST(RecoveryInstaller, NeverSaysDoneForASlotThatReadsBackWrong)
{
    Bench bench;
    auto installer = bench.installer();
    tick(installer, kTicksUntilSealed);
    bench.radio.flash.corrupt(kChunk);

    const auto checked = installer.tick();

    ASSERT_FALSE(checked.has_value());
    EXPECT_EQ(checked.error(), InstallRefusal::Digest);
    EXPECT_EQ(installer.stage(), InstallStage::Retrying);
    EXPECT_EQ(bench.recordedStage(), InstallStage::Erasing);
    EXPECT_TRUE(bench.radio.source.buffer.empty());
}

// uses-cert: stamp GOLD AD97-6145-DEAE-76EA
TEST(RecoveryInstaller, LeavesFlashAndRecordAloneWhenTheDownloadFails)
{
    Bench bench;
    bench.radio.source.offline = true;

    EXPECT_EQ(bench.restart(), InstallRefusal::Download);

    EXPECT_TRUE(bench.radio.flash.log().empty());
    EXPECT_FALSE(bench.radio.record.kept.has_value());
}

// uses-cert: stamp GOLD 0F3B-7002-C71D-A52C
TEST(RecoveryInstaller, LeavesFlashAloneWhenTheBytesAreNotTheImage)
{
    Bench bench;
    bench.radio.source.published[kBodyByte] = kErased;

    EXPECT_EQ(bench.restart(), InstallRefusal::Digest);

    EXPECT_TRUE(bench.radio.flash.log().empty());
    EXPECT_FALSE(bench.radio.record.kept.has_value());
    EXPECT_TRUE(bench.radio.source.buffer.empty());
}

// uses-cert: stamp GOLD 6AEF-C788-FEE2-6D95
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

// uses-cert: stamp GOLD FA66-FBB3-B43D-1236
TEST(RecoveryInstaller, ReadsNothingWhileTheBoardRefuses)
{
    Bench bench;
    bench.radio.facts.now.running = recovery::ImageTrust::OnTrial;

    EXPECT_EQ(bench.restart(), InstallRefusal::NotConfirmed);

    EXPECT_EQ(bench.radio.source.fetches, 0U);
    EXPECT_TRUE(bench.radio.flash.log().empty());
}

// uses-cert: stamp GOLD E4B8-F26B-8317-133A
TEST(RecoveryInstaller, NeverWritesASlotWithAProductionImage)
{
    Bench bench;
    bench.radio.slots.forced = boot::SlotContent::Production;

    EXPECT_EQ(bench.restart(), InstallRefusal::TargetProduction);

    EXPECT_EQ(bench.radio.source.fetches, 0U);
    EXPECT_TRUE(bench.radio.flash.log().empty());
}

// uses-cert: stamp GOLD 8AD2-8032-CC42-CD7E
TEST(RecoveryInstaller, NamesTheSlotOfTheRuleBeforeAnyChange)
{
    Bench bench;

    EXPECT_EQ(bench.restart(), std::nullopt);

    ASSERT_TRUE(bench.radio.flash.aimed.has_value());
    EXPECT_EQ(bench.radio.flash.aimed->index().value().value(), 1);
    const auto& named = bench.radio.flash.history.named;
    EXPECT_EQ(std::ranges::count(named, false), 0);
}

// uses-cert: stamp GOLD B9DB-C9B6-7E21-E062
TEST(RecoveryInstaller, TakesTheNameBackWhenTheRuleRefuses)
{
    Bench bench;
    static_cast<void>(bench.restart());
    bench.radio.slots.forced = boot::SlotContent::Production;

    EXPECT_EQ(bench.restart(), InstallRefusal::TargetProduction);

    EXPECT_FALSE(bench.radio.flash.aimed.has_value());
}

// uses-cert: stamp GOLD E777-597E-E187-DEC2
TEST(RecoveryInstaller, ErasesNothingWhenTheTryCannotBeRecorded)
{
    Bench bench;
    bench.radio.record.broken = true;

    EXPECT_EQ(bench.restart(), InstallRefusal::Record);

    EXPECT_TRUE(bench.radio.flash.log().empty());
}

// uses-cert: stamp GOLD 83CC-E78F-185C-A15C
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

// uses-cert: stamp GOLD 1329-1218-6247-5B32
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
    EXPECT_EQ(bench.recordedStage(), InstallStage::Erasing);
}

// uses-cert: stamp GOLD 32C9-C05E-8401-2C36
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

// uses-cert: stamp GOLD C459-8F5A-7C25-28DF
TEST(RecoveryInstaller, ReadsTheSlotEmptyAfterAFirstSectorThatFailed)
{
    Bench bench;
    auto installer = bench.installer();
    tick(installer, kTicksUntilSealed - 1);
    bench.radio.flash.broken = true;

    ASSERT_FALSE(installer.tick().has_value());

    EXPECT_EQ(bench.radio.flash.describe(), boot::SlotContent::Empty);
}

// uses-cert: stamp GOLD 58AF-50F1-BC45-C201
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

// uses-cert: stamp GOLD AB6B-B53E-D074-8963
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
