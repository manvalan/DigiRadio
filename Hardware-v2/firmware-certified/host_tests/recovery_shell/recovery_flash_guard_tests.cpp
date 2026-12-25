// uses-cert: stamp-file GOLD 80C7-B264-6A52-9086
/// @file
/// The board adapter of the recovery flash, over stand-ins of ESP-IDF: it
/// changes only the slot that does not run and that RecoveryTarget named.

#include <array>
#include <cstddef>

#include <gtest/gtest.h>

#include "esp_ota_ops.h"
#include "recovery/recovery_target.hpp"
#include "recovery_flash_guard_fixtures.hpp"
#include "recovery_shell/idf_recovery_flash_api.hpp"

namespace {

using namespace recovery_guard_test;

/// The slot the rule names when the table says that one runs.
// uses-cert: stamp GOLD 971D-8680-F482-7506
recovery::RecoverySlot namedWhenRunning(boot::SlotNumber running)
{
    const boot::SlotNumber first{0};
    const auto state = [running](boot::SlotNumber number) {
        return number == running ? boot::RunningState::Running
                                 : boot::RunningState::NotRunning;
    };
    const auto slot = [&state](boot::SlotNumber number) {
        return boot::SlotInfo::create(number, boot::SlotContent::Safe,
                                      state(number))
            .value();
    };
    return recovery::RecoveryTarget::select(slot(first),
                                            slot(boot::SlotNumber{1}))
        .value();
}

/// The second slot, as the rule names it while the first runs.
// uses-cert: stamp GOLD EEEA-4231-3347-AAEE
recovery::RecoverySlot secondSlot()
{
    return namedWhenRunning(boot::SlotNumber{0});
}

/// The adapter asked to change this partition for this slot: both calls.
// uses-cert: stamp GOLD A998-4C5F-7D25-B13F
bool changes(const esp_partition_t* partition,
             const recovery::RecoverySlot& slot)
{
    recovery_shell::IdfRecoveryFlashApi api;
    const recovery_shell::AimedPartition aimed{
        slot, reinterpret_cast<boot_shell::PartitionRef>(partition)};
    const std::array<std::byte, 1> data{};
    const bool erased = api.erase(aimed, 0, kSector).has_value();
    const bool written = api.write(aimed, 0, data).has_value();
    EXPECT_EQ(erased, written);
    return erased || written;
}

/// The adapter refuses the partition and no call reaches the flash.
// uses-cert: stamp GOLD F11D-88D2-15F2-5127
void expectRefused(const esp_partition_t& partition,
                   const recovery::RecoverySlot& slot)
{
    EXPECT_FALSE(changes(&partition, slot));
    EXPECT_EQ(partition.erases + partition.writes, 0U);
}

}  // namespace

// uses-cert: stamp GOLD 5F71-89EA-81CA-9D72
const esp_partition_t* esp_partition_find_first(
    esp_partition_type_t type, esp_partition_subtype_t subtype, const char*)
{
    for (const esp_partition_t* slot : {&kOtaSlot0, &kOtaSlot1}) {
        if (slot->type == type && slot->subtype == subtype) {
            return slot;
        }
    }
    return nullptr;
}

// uses-cert: stamp GOLD 6C5C-FCBE-02BE-8389
esp_err_t esp_partition_erase_range(const esp_partition_t* partition,
                                    std::size_t, std::size_t)
{
    ++partition->erases;
    return ESP_OK;
}

// uses-cert: stamp GOLD 431B-F4CD-0059-DFB0
esp_err_t esp_partition_write(const esp_partition_t* partition, std::size_t,
                              const void*, std::size_t)
{
    ++partition->writes;
    return ESP_OK;
}

// uses-cert: stamp GOLD FB5E-702B-05BB-0BF8
esp_err_t esp_partition_get_sha256(const esp_partition_t*, std::uint8_t*)
{
    return ESP_OK;
}

/// The firmware runs from the first slot.
// uses-cert: stamp GOLD 3EA9-68F7-24A3-F557
const esp_partition_t* esp_ota_get_running_partition()
{
    return &kOtaSlot0;
}

// uses-cert: stamp GOLD 8C1C-2645-064A-ADB1
TEST(RecoveryFlashGuard, ChangesTheNamedSlotThatDoesNotRun)
{
    const esp_partition_t second = kOtaSlot1;

    EXPECT_TRUE(changes(&second, secondSlot()));

    EXPECT_EQ(second.erases, 1U);
    EXPECT_EQ(second.writes, 1U);
}

// uses-cert: stamp GOLD B2E8-3FC0-107A-381B
TEST(RecoveryFlashGuard, RefusesNvs)
{
    expectRefused(esp_partition_t{kNvs}, secondSlot());
}

// uses-cert: stamp GOLD B27E-88EB-04DB-934E
TEST(RecoveryFlashGuard, RefusesOtaData)
{
    expectRefused(esp_partition_t{kOtaData}, secondSlot());
}

// uses-cert: stamp GOLD 502B-8D37-0A43-AF73
TEST(RecoveryFlashGuard, RefusesTheSi4684Store)
{
    expectRefused(esp_partition_t{kSi4684Store}, secondSlot());
}

// uses-cert: stamp GOLD 1254-2CE9-E19E-0B48
TEST(RecoveryFlashGuard, RefusesADataEntryThatPosesAsTheNamedSlot)
{
    esp_partition_t posing = kOtaSlot1;
    posing.type = ESP_PARTITION_TYPE_DATA;

    expectRefused(posing, secondSlot());
}

/// The name was given by a table that was wrong about which slot runs.
// uses-cert: stamp GOLD 5DEB-FE81-692E-B59A
TEST(RecoveryFlashGuard, RefusesTheRunningSlotEvenIfNamed)
{
    const esp_partition_t running = kOtaSlot0;

    expectRefused(running, namedWhenRunning(boot::SlotNumber{1}));
}

// uses-cert: stamp GOLD 507E-4900-9AB3-8D55
TEST(RecoveryFlashGuard, RefusesTheOtherSlotThatIsNotNamed)
{
    const esp_partition_t second = kOtaSlot1;

    expectRefused(second, namedWhenRunning(boot::SlotNumber{1}));
}

// uses-cert: stamp GOLD 8819-EBEF-518A-42CA
TEST(RecoveryFlashGuard, RefusesAnEntryAtTheAddressUnderAnotherName)
{
    esp_partition_t renamed = kOtaSlot1;
    renamed.label[0] = 'x';

    expectRefused(renamed, secondSlot());
}

// uses-cert: stamp GOLD F0C2-AF0D-F1E0-70F0
TEST(RecoveryFlashGuard, RefusesAnEntryOfTheNameAtAnotherAddress)
{
    esp_partition_t moved = kOtaSlot1;
    moved.address = kNvs.address;

    expectRefused(moved, secondSlot());
}

// uses-cert: stamp GOLD 54BB-2018-B6D3-2CCA
TEST(RecoveryFlashGuard, RefusesNoPartition)
{
    EXPECT_FALSE(changes(nullptr, secondSlot()));
}
