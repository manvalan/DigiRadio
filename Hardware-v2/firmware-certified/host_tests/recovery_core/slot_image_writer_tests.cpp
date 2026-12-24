// uses-cert: stamp-file GOLD 6336-9A91-2763-CCB1
/// @file
/// Host tests of the writing of the recovery slot.

#include <optional>

#include <gtest/gtest.h>

#include "fake_slot_flash.hpp"
#include "recovery/slot_image_writer.hpp"

namespace {

using namespace recovery_test;
using recovery::InstallRefusal;
using recovery::InstallStage;

/// A writer of the new image over a slot that holds the old one.
// uses-cert: stamp GOLD D560-4B53-12AE-A8F2
struct Bench {
    Bytes image = recoveryImage();
    recovery::RecoveryEntry entry = entryOf(image);
    FakeSlotFlash flash{oldRecoveryImage()};
    recovery::SlotImageWriter writer{flash, {image, entry.fileDigest()}};

    /// Makes this many moves.
    // uses-cert: stamp GOLD 4A33-F50E-9247-B26E
    void move(std::size_t count)
    {
        for (std::size_t made = 0; made < count; ++made) {
            ASSERT_TRUE(writer.step().has_value());
        }
    }
};

// uses-cert: stamp GOLD BB80-A8A7-8CE9-E3D8
TEST(SlotImageWriter, ErasesInChunksThenWritesTheFirstSectorLast)
{
    Bench bench;

    bench.move(kWriteMoves);

    const core::Size<core::bytes> none{0};
    const std::vector<Operation> expected = {
        {Move::Erase, none, kChunk},
        {Move::Erase, kChunk, kChunk},
        {Move::Erase, kChunk * 2, kChunk},
        {Move::Write, kSector, kChunk},
        {Move::Write, kSector + kChunk, kChunk},
        {Move::Write, kSector + (kChunk * 2),
         bench.entry.size().value() - kSector - (kChunk * 2)},
        {Move::Write, none, kSector}};
    EXPECT_EQ(bench.flash.log(), expected);
}

// uses-cert: stamp GOLD A258-5A03-8ABE-CA12
TEST(SlotImageWriter, EndsDoneWithTheImageInTheSlot)
{
    Bench bench;

    bench.move(kWriteMoves);

    EXPECT_EQ(bench.writer.step(), InstallStage::Done);
    EXPECT_TRUE(bench.flash.holds(bench.image));
    EXPECT_EQ(bench.flash.describe(), boot::SlotContent::Safe);
    EXPECT_EQ(bench.flash.log().size(), kWriteMoves - 1);
}

// uses-cert: stamp GOLD 3B86-FA4E-A794-939A
TEST(SlotImageWriter, SaysWhereItIsAfterEveryMove)
{
    Bench bench;

    bench.move(kEraseMoves - 1);
    EXPECT_EQ(bench.writer.step(), InstallStage::Writing);
    bench.move(kSealingMove - kEraseMoves - 2);
    EXPECT_EQ(bench.writer.step(), InstallStage::Sealing);
    EXPECT_EQ(bench.writer.step(), InstallStage::Checking);
    EXPECT_EQ(bench.writer.step(), InstallStage::Done);
}

// uses-cert: stamp GOLD 9FF3-AD9C-0F16-7E72
TEST(SlotImageWriter, LeavesTheSlotEmptyAfterACutBeforeTheFirstSector)
{
    for (std::size_t cut = 1; cut < kSealingMove; ++cut) {
        Bench bench;

        bench.move(cut);

        EXPECT_EQ(bench.flash.describe(), boot::SlotContent::Empty) << cut;
    }
}

// uses-cert: stamp GOLD B68B-F8DD-B7A5-1B29
TEST(SlotImageWriter, ReportsAReadBackThatDiffers)
{
    Bench bench;
    bench.move(kSealingMove);
    bench.flash.corrupt(kChunk);

    const auto checked = bench.writer.step();

    ASSERT_FALSE(checked.has_value());
    EXPECT_EQ(checked.error(), InstallRefusal::Digest);
}

// uses-cert: stamp GOLD 7C09-EF0B-DDD9-1134
TEST(SlotImageWriter, ReportsADifferenceTheImageDigestDoesNotSee)
{
    Bench bench;
    bench.move(kSealingMove);
    bench.flash.corrupt(bench.entry.size().value() - kOneByte);

    const auto checked = bench.writer.step();

    ASSERT_FALSE(checked.has_value());
    EXPECT_EQ(checked.error(), InstallRefusal::Digest);
}

// uses-cert: stamp GOLD 2B0B-17B3-BE39-08D0
TEST(SlotImageWriter, ReportsAnImageDigestThatIsNotTheDownloadedOne)
{
    Bench bench;
    bench.move(kSealingMove);
    bench.flash.report(fakeDigest(bench.image));

    const auto checked = bench.writer.step();

    ASSERT_FALSE(checked.has_value());
    EXPECT_EQ(checked.error(), InstallRefusal::Digest);
}

// uses-cert: stamp GOLD 7B3D-C8EE-EF37-1929
TEST(SlotImageWriter, ReportsAnImageDigestThatCannotBeRead)
{
    Bench bench;
    bench.move(kSealingMove);
    bench.flash.report(std::unexpected(recovery::SlotFlashError::Failed));

    const auto checked = bench.writer.step();

    ASSERT_FALSE(checked.has_value());
    EXPECT_EQ(checked.error(), InstallRefusal::Flash);
}

// uses-cert: stamp GOLD D09C-88A0-05E5-B202
TEST(SlotImageWriter, ReportsAFlashThatFails)
{
    for (const std::size_t before :
         {std::size_t{0}, kEraseMoves, kSealingMove - 1}) {
        Bench bench;
        bench.move(before);
        bench.flash.broken = true;

        const auto moved = bench.writer.step();

        ASSERT_FALSE(moved.has_value()) << before;
        EXPECT_EQ(moved.error(), InstallRefusal::Flash);
    }
}

}  // namespace
