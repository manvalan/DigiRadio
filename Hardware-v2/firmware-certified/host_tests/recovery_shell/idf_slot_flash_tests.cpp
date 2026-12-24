// uses-cert: stamp-file GOLD C6DF-4C7F-94E7-9EA7
/// @file
/// The other slot: which one it is, what reaches it and its digests.

#include <gtest/gtest.h>

#include "boot_shell/ota_subtypes.hpp"
#include "fake_esp_ota_api.hpp"
#include "recovery_shell/esp_sha256.hpp"
#include "recovery_shell/idf_slot_flash.hpp"
#include "recovery_shell/psram_backup.hpp"
#include "recovery_shell_test_constants.hpp"
#include "shell_fakes.hpp"

namespace {

using namespace recovery_shell_test;

/// A flash with both OTA slots, the first one running.
// uses-cert: stamp GOLD 7AA8-C2AD-2BB1-E8AC
struct Rig {
    boot_shell_test::FakeFlash partitions;
    boot_shell::PartitionRef first = partitions.addPartition(
        boot_shell::subtypeOfSlot(0),
        std::vector<std::uint8_t>(kPartitionBytes, 0));
    boot_shell::PartitionRef second = partitions.addPartition(
        boot_shell::subtypeOfSlot(1),
        std::vector<std::uint8_t>(kPartitionBytes, kFill));
    boot_shell_test::FakeEspOtaApi ota{partitions,
                                       boot_shell::subtypeOfSlot(0)};
    FakeRecoveryFlash flash;
    FakeHash hash;
    recovery_shell::IdfSlotFlash slot{{ota, flash, hash}};
};

// uses-cert: stamp GOLD 16DE-47F8-7676-AECE
recovery::SlotOffset at(core::Size<core::bytes> place)
{
    return recovery::SlotOffset{place};
}

// uses-cert: stamp GOLD CB2B-5D43-A9B9-23B8
recovery::ImageSize digested()
{
    return recovery::ImageSize::make(
               core::Size<core::bytes>{kDigestedBytes})
        .value();
}

}  // namespace

// uses-cert: stamp GOLD 46FE-0597-9C6E-4849
TEST(IdfSlotFlash, ErasesAndWritesTheSlotThatIsNotRunning)
{
    Rig rig;
    const recovery_test::Bytes data(kBufferBytes);

    EXPECT_TRUE(rig.slot.erase(at(kPlace), {kPiece}));
    EXPECT_TRUE(rig.slot.write(at(kPlace), data));

    const std::size_t place = kPlace.value();
    EXPECT_EQ(rig.flash.erased.front(),
              (FlashChange{rig.second, place, kPiece.value()}));
    EXPECT_EQ(rig.flash.written.front(),
              (FlashChange{rig.second, place, data.size()}));
}

// uses-cert: stamp GOLD 6737-49C8-B22D-5B61
TEST(IdfSlotFlash, WritesTheFirstSlotWhenTheSecondRuns)
{
    Rig rig;
    boot_shell_test::FakeEspOtaApi ota{rig.partitions,
                                       boot_shell::subtypeOfSlot(1)};
    recovery_shell::IdfSlotFlash slot{{ota, rig.flash, rig.hash}};

    EXPECT_TRUE(slot.erase(at(kPlace), {kPiece}));

    EXPECT_EQ(rig.flash.erased.front().partition, rig.first);
}

// uses-cert: stamp GOLD 38CE-B2CC-CAEA-19C3
TEST(IdfSlotFlash, TouchesNothingWhenNoOtaSlotRuns)
{
    Rig rig;
    boot_shell_test::FakeEspOtaApi ota{rig.partitions, kFactorySubtype};
    recovery_shell::IdfSlotFlash slot{{ota, rig.flash, rig.hash}};

    EXPECT_FALSE(slot.erase(at(kPlace), {kPiece}));
    EXPECT_FALSE(slot.imageDigest());
    EXPECT_FALSE(slot.fileDigest(digested()));
    EXPECT_TRUE(rig.flash.erased.empty());
}

// uses-cert: stamp GOLD BA94-DC75-1819-5058
TEST(IdfSlotFlash, RefusesBytesPastTheSlot)
{
    Rig rig;

    EXPECT_FALSE(rig.slot.erase(at(kPastSlot), {kPiece}));
    EXPECT_FALSE(rig.slot.erase(at(kLastSector), {kTwoSectors}));

    EXPECT_TRUE(rig.flash.erased.empty());
}

// uses-cert: stamp GOLD 40BB-E0D0-7CEC-232F
TEST(IdfSlotFlash, AFailedOperationIsTold)
{
    Rig rig;
    rig.flash.broken = true;

    EXPECT_FALSE(rig.slot.erase(at(kPlace), {kPiece}));
    EXPECT_FALSE(rig.slot.write(at(kPlace), recovery_test::Bytes(1)));
}

// uses-cert: stamp GOLD FC25-4EC5-C22F-21FC
TEST(IdfSlotFlash, TheFileDigestCoversExactlyTheLength)
{
    Rig rig;

    const auto digest = rig.slot.fileDigest(digested());

    const recovery_test::Bytes held(kDigestedBytes, std::byte{kFill});
    ASSERT_TRUE(digest.has_value());
    EXPECT_EQ(rig.hash.added, held);
    EXPECT_EQ(*digest, recovery_test::fakeDigest(held));
}

// uses-cert: stamp GOLD 49C7-09C9-2E0A-401B
TEST(IdfSlotFlash, AnUnreadableSlotHasNoDigest)
{
    Rig rig;
    rig.ota.state.partitionFaults.read = boot_shell::kEspFail;
    EXPECT_FALSE(rig.slot.fileDigest(digested()));

    rig.ota.state.partitionFaults.read = boot_shell::kEspOk;
    rig.hash.broken = true;
    EXPECT_FALSE(rig.slot.fileDigest(digested()));
}

// uses-cert: stamp GOLD D447-8654-20FD-0428
TEST(IdfSlotFlash, TheImageDigestIsTheOneOfThePartition)
{
    Rig rig;

    EXPECT_TRUE(rig.slot.imageDigest());
    rig.flash.appended.reset();
    EXPECT_FALSE(rig.slot.imageDigest());
}

// uses-cert: stamp GOLD A2F3-22E3-1BB9-FB46
TEST(IdfSlotFlash, ReadsTheBytesOfTheOtherSlot)
{
    Rig rig;
    recovery_test::Bytes into(kBufferBytes);

    EXPECT_TRUE(rig.slot.read(at(kPlace), into));

    EXPECT_EQ(into, recovery_test::Bytes(kBufferBytes, std::byte{kFill}));
    EXPECT_FALSE(rig.slot.read(at(kPastSlot), into));
    rig.ota.state.partitionFaults.read = boot_shell::kEspFail;
    EXPECT_FALSE(rig.slot.read(at(kPlace), into));
}

// uses-cert: stamp GOLD 35DF-809A-9730-28A1
TEST(PsramBackup, KeepsTheFileUntilItIsDiscarded)
{
    FakeHeap heap;
    recovery_shell::PsramBackup backup{heap};
    backup.reserve(kBufferBytes);
    EXPECT_EQ(backup.room().size(), kBufferBytes);
    EXPECT_FALSE(backup.kept().has_value());

    backup.keep(recovery_test::fakeDigest({}));

    EXPECT_EQ(backup.kept()->bytes.size(), kBufferBytes);
    backup.discard();
    EXPECT_FALSE(backup.kept().has_value());
    EXPECT_EQ(heap.blocks.live, 0);
}

// uses-cert: stamp GOLD 65F5-8ECF-119D-D3A1
TEST(PsramBackup, ForgetsTheFileWhenThereIsNoRoom)
{
    FakeHeap heap;
    recovery_shell::PsramBackup backup{heap};
    backup.reserve(kBufferBytes);
    backup.keep(recovery_test::fakeDigest({}));
    heap.full = true;

    backup.reserve(kBufferBytes);

    EXPECT_TRUE(backup.room().empty());

    EXPECT_FALSE(backup.kept().has_value());
}

// uses-cert: stamp GOLD 74A0-2B78-8022-8E61
TEST(EspSha256, GivesTheDigestOfTheSeamOrNothing)
{
    FakeHash hash;
    const recovery_shell::EspSha256 sha{hash};
    const recovery_test::Bytes data(kBufferBytes, std::byte{kFill});

    EXPECT_EQ(sha.of(data), recovery_test::fakeDigest(data));
    hash.broken = true;
    EXPECT_EQ(sha.of(data), std::nullopt);
}
