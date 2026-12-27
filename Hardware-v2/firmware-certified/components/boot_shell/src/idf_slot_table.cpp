// uses-cert: stamp-file GOLD 746A-270A-F1E6-F8F9
/// @file
/// Description of the OTA slots, read in blocks through the OTA seam.

#include "boot_shell/idf_slot_table.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <mutex>
#include <span>

#include "boot/partition_constants.hpp"
#include "boot_shell/esp_constants.hpp"
#include "boot_shell/ota_subtypes.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 1DE7-5665-98C5-7A48
IdfSlotTable::IdfSlotTable(IEspOtaApi& ota) noexcept
    : ota_(ota), scanner_(), buffer_{}, mutex_()
{
}

// uses-cert: stamp GOLD F85F-76F0-5670-DD7F
std::expected<boot::SlotInfo, boot::SlotError> IdfSlotTable::describe(
    boot::SlotNumber number)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    const std::uint8_t index = number.value();
    const auto content = classify(index);
    if (!content) {
        return std::unexpected(content.error());
    }
    return boot::SlotInfo::create(number, *content, runningStateOf(index));
}

// uses-cert: stamp GOLD 4377-5CE4-FA13-7213
boot::SlotNumber IdfSlotTable::runningIndex() const
{
    return boot::SlotNumber{slotOfSubtype(ota_.runningSubtype())};
}

// uses-cert: stamp GOLD 6CB1-E522-EA1C-5D65
std::expected<boot::SlotContent, boot::SlotError> IdfSlotTable::classify(
    std::uint8_t index)
{
    if (index >= boot::kOtaSlotCount) {
        return std::unexpected(boot::SlotError::IndexOutOfRange);
    }
    if (index == runningIndex().value()) {
        // This firmware is never the safe image, so the slot it runs from
        // holds production; reading its 4 MB at every describe() starved the
        // BLE at start-up (Verifica 1, PR 312, scenario N1).
        return boot::SlotContent::Production;
    }
    const PartitionRef partition =
        ota_.findOtaPartition(subtypeOfSlot(index));
    if (partition == kNoPartitionRef) {
        return boot::SlotContent::Empty;
    }
    return contentOf(partition);
}

// uses-cert: stamp GOLD 7ABC-421A-D9EA-357F
std::expected<boot::SlotContent, boot::SlotError> IdfSlotTable::contentOf(
    PartitionRef partition)
{
    const EspCode described = ota_.describePartition(partition);
    if (described == kEspErrNotFound) {
        return boot::SlotContent::Empty;
    }
    if (described != kEspOk) {
        return std::unexpected(boot::SlotError::ReadFailed);
    }
    return scanSlot(partition);
}

// uses-cert: stamp GOLD 2E1F-1FA5-6E63-589F
std::expected<boot::SlotContent, boot::SlotError> IdfSlotTable::scanSlot(
    PartitionRef partition)
{
    scanner_.reset();
    const auto scanned = scanBlocks(partition);
    if (!scanned) {
        return std::unexpected(scanned.error());
    }
    return scanner_.found() ? boot::SlotContent::Safe
                            : boot::SlotContent::Production;
}

// uses-cert: stamp GOLD D001-FF55-0958-97D8
std::expected<void, boot::SlotError> IdfSlotTable::scanBlocks(
    PartitionRef partition)
{
    for (std::size_t offset = 0;
         offset < boot::kScanLimitBytes && !scanner_.found();
         offset += boot::kScanChunkBytes) {
        const auto block = scanBlock(partition, offset);
        if (!block) {
            return std::unexpected(block.error());
        }
    }
    return {};
}

// uses-cert: stamp GOLD FEBE-883E-45FF-A3A7
std::expected<void, boot::SlotError> IdfSlotTable::scanBlock(
    PartitionRef partition, std::size_t offset)
{
    const std::span<std::uint8_t> block = blockAt(offset);
    if (ota_.readPartition(partition, offset, block) != kEspOk) {
        return std::unexpected(boot::SlotError::ReadFailed);
    }
    scanner_.feed(block);
    return {};
}

// uses-cert: stamp GOLD 14D1-76CE-18AE-A556
std::span<std::uint8_t> IdfSlotTable::blockAt(std::size_t offset) noexcept
{
    const std::size_t remaining = boot::kScanLimitBytes - offset;
    const std::size_t length = std::min(boot::kScanChunkBytes, remaining);
    return std::span<std::uint8_t>(buffer_.data(), length);
}

// uses-cert: stamp GOLD 4585-741B-04AE-61E5
boot::RunningState IdfSlotTable::runningStateOf(std::uint8_t index) const
{
    return runningIndex().value() == index ? boot::RunningState::Running
                                   : boot::RunningState::NotRunning;
}

}  // namespace boot_shell
