// uses-cert: stamp-file GOLD 1024-EB18-62BC-8115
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

/// The slot the rule names while the slot of this index runs.
// uses-cert: stamp GOLD 0BF0-B9F3-FEDA-3F48
recovery::RecoverySlot namedSlot(std::uint8_t running)
{
    const auto slot = [running](std::uint8_t index) {
        return boot::SlotInfo::create(
                   boot::SlotNumber{index}, boot::SlotContent::Safe,
                   index == running ? boot::RunningState::Running
                                    : boot::RunningState::NotRunning)
            .value();
    };
    return recovery::RecoveryTarget::select(slot(0), slot(1)).value();
}

/// A flash with both OTA slots, the first one running.
// uses-cert: stamp GOLD B598-30DC-B00C-4D60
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

    // uses-cert: stamp GOLD 3B0D-C8F4-2098-E40B
    Rig() { slot.aim(namedSlot(0)); }
};

// uses-cert: stamp GOLD 54BE-90E9-8F81-BF8F
recovery::SlotOffset at(core::Size<core::bytes> place)
{
    return recovery::SlotOffset{place};
}

// uses-cert: stamp GOLD 848A-853F-ABA2-1251
recovery::ImageSize digested()
{
    return recovery::ImageSize::make(
               core::Size<core::bytes>{kDigestedBytes})
        .value();
}

}  // namespace

// uses-cert: stamp GOLD FD81-9407-5FA0-CA89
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

// uses-cert: stamp GOLD 6478-DC8A-1B0C-5A2B
TEST(IdfSlotFlash, WritesTheFirstSlotWhenTheSecondRuns)
{
    Rig rig;
    boot_shell_test::FakeEspOtaApi ota{rig.partitions,
                                       boot_shell::subtypeOfSlot(1)};
    recovery_shell::IdfSlotFlash slot{{ota, rig.flash, rig.hash}};
    slot.aim(namedSlot(1));

    EXPECT_TRUE(slot.erase(at(kPlace), {kPiece}));

    EXPECT_EQ(rig.flash.erased.front().partition, rig.first);
}

// uses-cert: stamp GOLD F788-AE74-EE02-8DA2
TEST(IdfSlotFlash, TouchesNothingWhenNoOtaSlotRuns)
{
    Rig rig;
    boot_shell_test::FakeEspOtaApi ota{rig.partitions, kFactorySubtype};
    recovery_shell::IdfSlotFlash slot{{ota, rig.flash, rig.hash}};
    slot.aim(namedSlot(0));

    EXPECT_FALSE(slot.erase(at(kPlace), {kPiece}));
    EXPECT_FALSE(slot.imageDigest());
    EXPECT_FALSE(slot.fileDigest(digested()));
    EXPECT_TRUE(rig.flash.erased.empty());
}

// uses-cert: stamp GOLD AF2D-9A52-465F-A55F
TEST(IdfSlotFlash, ChangesNothingUntilASlotIsNamed)
{
    Rig rig;
    rig.slot.aim(std::nullopt);

    EXPECT_FALSE(rig.slot.erase(at(kPlace), {kPiece}));
    EXPECT_FALSE(rig.slot.write(at(kPlace), recovery_test::Bytes(1)));

    EXPECT_TRUE(rig.flash.erased.empty());
    EXPECT_TRUE(rig.flash.written.empty());
}

// uses-cert: stamp GOLD CBD9-33D2-F9F5-22BC
TEST(IdfSlotFlash, PassesTheNamedSlotWithEveryChange)
{
    Rig rig;

    EXPECT_TRUE(rig.slot.erase(at(kPlace), {kPiece}));

    EXPECT_EQ(rig.flash.named.front(), namedSlot(0).index());
}

// uses-cert: stamp GOLD D466-F54B-6202-7C7C
TEST(IdfSlotFlash, RefusesBytesPastTheSlot)
{
    Rig rig;

    EXPECT_FALSE(rig.slot.erase(at(kPastSlot), {kPiece}));
    EXPECT_FALSE(rig.slot.erase(at(kLastSector), {kTwoSectors}));

    EXPECT_TRUE(rig.flash.erased.empty());
}

// uses-cert: stamp GOLD BDBC-2C78-A1A3-19A4
TEST(IdfSlotFlash, AFailedOperationIsTold)
{
    Rig rig;
    rig.flash.broken = true;

    EXPECT_FALSE(rig.slot.erase(at(kPlace), {kPiece}));
    EXPECT_FALSE(rig.slot.write(at(kPlace), recovery_test::Bytes(1)));
}

// uses-cert: stamp GOLD DD43-A2E7-A8A3-DA1E
TEST(IdfSlotFlash, TheFileDigestCoversExactlyTheLength)
{
    Rig rig;

    const auto digest = rig.slot.fileDigest(digested());

    const recovery_test::Bytes held(kDigestedBytes, std::byte{kFill});
    ASSERT_TRUE(digest.has_value());
    EXPECT_EQ(rig.hash.added, held);
    EXPECT_EQ(*digest, recovery_test::fakeDigest(held));
}

// uses-cert: stamp GOLD 121B-98A3-A09C-0B2F
TEST(IdfSlotFlash, AnUnreadableSlotHasNoDigest)
{
    Rig rig;
    rig.ota.state.partitionFaults.read = boot_shell::kEspFail;
    EXPECT_FALSE(rig.slot.fileDigest(digested()));

    rig.ota.state.partitionFaults.read = boot_shell::kEspOk;
    rig.hash.broken = true;
    EXPECT_FALSE(rig.slot.fileDigest(digested()));
}

// uses-cert: stamp GOLD 7BB7-7E9F-735D-9883
TEST(IdfSlotFlash, TheImageDigestIsTheOneOfThePartition)
{
    Rig rig;

    EXPECT_TRUE(rig.slot.imageDigest());
    rig.flash.appended.reset();
    EXPECT_FALSE(rig.slot.imageDigest());
}

// uses-cert: stamp GOLD ECDA-DC6D-07CE-3579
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

// uses-cert: stamp GOLD A9C2-CEC3-91E9-766E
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

// uses-cert: stamp GOLD D3AF-0741-3E54-BEB1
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

// uses-cert: stamp GOLD A0AD-D2CF-440F-5222
TEST(EspSha256, GivesTheDigestOfTheSeamOrNothing)
{
    FakeHash hash;
    const recovery_shell::EspSha256 sha{hash};
    const recovery_test::Bytes data(kBufferBytes, std::byte{kFill});

    EXPECT_EQ(sha.of(data), recovery_test::fakeDigest(data));
    hash.broken = true;
    EXPECT_EQ(sha.of(data), std::nullopt);
}
