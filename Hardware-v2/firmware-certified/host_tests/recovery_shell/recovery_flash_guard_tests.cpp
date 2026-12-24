// uses-cert: stamp-file GOLD 74C5-0D39-A6E7-2CB8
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
// uses-cert: stamp GOLD 5088-B5D2-F6D0-1270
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
// uses-cert: stamp GOLD 96BE-6C2A-977F-15AD
recovery::RecoverySlot secondSlot()
{
    return namedWhenRunning(boot::SlotNumber{0});
}

/// The adapter asked to change this partition for this slot: both calls.
// uses-cert: stamp GOLD 450D-35BB-FE4E-F4E7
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
// uses-cert: stamp GOLD 3442-2DC6-6D65-F93F
void expectRefused(const esp_partition_t& partition,
                   const recovery::RecoverySlot& slot)
{
    EXPECT_FALSE(changes(&partition, slot));
    EXPECT_EQ(partition.erases + partition.writes, 0U);
}

}  // namespace

// uses-cert: stamp GOLD 4445-EB2B-3701-E497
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

// uses-cert: stamp GOLD BC82-7AAE-7069-C804
esp_err_t esp_partition_erase_range(const esp_partition_t* partition,
                                    std::size_t, std::size_t)
{
    ++partition->erases;
    return ESP_OK;
}

// uses-cert: stamp GOLD 5548-D95F-4B8E-9B80
esp_err_t esp_partition_write(const esp_partition_t* partition, std::size_t,
                              const void*, std::size_t)
{
    ++partition->writes;
    return ESP_OK;
}

// uses-cert: stamp GOLD DCB2-AF1E-E197-C07E
esp_err_t esp_partition_get_sha256(const esp_partition_t*, std::uint8_t*)
{
    return ESP_OK;
}

/// The firmware runs from the first slot.
// uses-cert: stamp GOLD 9CF9-C222-7A50-4B4E
const esp_partition_t* esp_ota_get_running_partition()
{
    return &kOtaSlot0;
}

// uses-cert: stamp GOLD 9345-EB1C-2319-9DE6
TEST(RecoveryFlashGuard, ChangesTheNamedSlotThatDoesNotRun)
{
    const esp_partition_t second = kOtaSlot1;

    EXPECT_TRUE(changes(&second, secondSlot()));

    EXPECT_EQ(second.erases, 1U);
    EXPECT_EQ(second.writes, 1U);
}

// uses-cert: stamp GOLD 7634-53DB-2D35-23AA
TEST(RecoveryFlashGuard, RefusesNvs)
{
    expectRefused(esp_partition_t{kNvs}, secondSlot());
}

// uses-cert: stamp GOLD 5907-4254-A7F8-1C1A
TEST(RecoveryFlashGuard, RefusesOtaData)
{
    expectRefused(esp_partition_t{kOtaData}, secondSlot());
}

// uses-cert: stamp GOLD 36E8-BD1B-97DD-F4A3
TEST(RecoveryFlashGuard, RefusesTheSi4684Store)
{
    expectRefused(esp_partition_t{kSi4684Store}, secondSlot());
}

// uses-cert: stamp GOLD 28EA-6BB3-85B4-4BC3
TEST(RecoveryFlashGuard, RefusesADataEntryThatPosesAsTheNamedSlot)
{
    esp_partition_t posing = kOtaSlot1;
    posing.type = ESP_PARTITION_TYPE_DATA;

    expectRefused(posing, secondSlot());
}

/// The name was given by a table that was wrong about which slot runs.
// uses-cert: stamp GOLD 0962-17CE-5D9E-2D1F
TEST(RecoveryFlashGuard, RefusesTheRunningSlotEvenIfNamed)
{
    const esp_partition_t running = kOtaSlot0;

    expectRefused(running, namedWhenRunning(boot::SlotNumber{1}));
}

// uses-cert: stamp GOLD 735D-EE8E-53A0-6783
TEST(RecoveryFlashGuard, RefusesTheOtherSlotThatIsNotNamed)
{
    const esp_partition_t second = kOtaSlot1;

    expectRefused(second, namedWhenRunning(boot::SlotNumber{1}));
}

// uses-cert: stamp GOLD 7818-D5F1-B7E9-823E
TEST(RecoveryFlashGuard, RefusesAnEntryAtTheAddressUnderAnotherName)
{
    esp_partition_t renamed = kOtaSlot1;
    renamed.label[0] = 'x';

    expectRefused(renamed, secondSlot());
}

// uses-cert: stamp GOLD 5A99-F3B0-75B8-2A06
TEST(RecoveryFlashGuard, RefusesAnEntryOfTheNameAtAnotherAddress)
{
    esp_partition_t moved = kOtaSlot1;
    moved.address = kNvs.address;

    expectRefused(moved, secondSlot());
}

// uses-cert: stamp GOLD 68FA-8FB5-71A1-D9AC
TEST(RecoveryFlashGuard, RefusesNoPartition)
{
    EXPECT_FALSE(changes(nullptr, secondSlot()));
}
