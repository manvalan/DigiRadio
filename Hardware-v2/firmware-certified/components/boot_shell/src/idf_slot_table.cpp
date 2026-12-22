// uses-cert: stamp-file GOLD 032A-F292-D80C-F096
/// @file
/// Description of the OTA slots, read in blocks through the OTA seam.

#include "boot_shell/idf_slot_table.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>

#include "boot/partition_constants.hpp"
#include "boot_shell/esp_constants.hpp"
#include "boot_shell/ota_subtypes.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 2E92-01A8-948C-923A
IdfSlotTable::IdfSlotTable(IEspOtaApi& ota) noexcept
    : ota_(ota), scanner_(), buffer_{}
{
}

// uses-cert: stamp GOLD 9FDF-8A85-F406-FF07
std::expected<boot::SlotInfo, boot::SlotError> IdfSlotTable::describe(
    boot::SlotNumber number)
{
    const std::uint8_t index = number.value();
    const auto content = classify(index);
    if (!content) {
        return std::unexpected(content.error());
    }
    return boot::SlotInfo::create(number, *content, runningStateOf(index));
}

// uses-cert: stamp GOLD F654-42E1-D798-43E8
boot::SlotNumber IdfSlotTable::runningIndex() const
{
    return boot::SlotNumber{slotOfSubtype(ota_.runningSubtype())};
}

// uses-cert: stamp GOLD E8BA-37A6-4678-E624
std::expected<boot::SlotContent, boot::SlotError> IdfSlotTable::classify(
    std::uint8_t index)
{
    if (index >= boot::kOtaSlotCount) {
        return std::unexpected(boot::SlotError::IndexOutOfRange);
    }
    const PartitionRef partition =
        ota_.findOtaPartition(subtypeOfSlot(index));
    if (partition == kNoPartitionRef) {
        return boot::SlotContent::Empty;
    }
    return contentOf(partition);
}

// uses-cert: stamp GOLD DAFF-5DD4-0ACC-609C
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

// uses-cert: stamp GOLD 3E83-16F1-48E4-5742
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

// uses-cert: stamp GOLD 9CD8-E908-E7B3-1999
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

// uses-cert: stamp GOLD 404C-9722-786B-CC2C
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

// uses-cert: stamp GOLD 7530-3242-B7A3-15E6
std::span<std::uint8_t> IdfSlotTable::blockAt(std::size_t offset) noexcept
{
    const std::size_t remaining = boot::kScanLimitBytes - offset;
    const std::size_t length = std::min(boot::kScanChunkBytes, remaining);
    return std::span<std::uint8_t>(buffer_.data(), length);
}

// uses-cert: stamp GOLD 6821-DFF3-8E99-1AAC
boot::RunningState IdfSlotTable::runningStateOf(std::uint8_t index) const
{
    return runningIndex().value() == index ? boot::RunningState::Running
                                   : boot::RunningState::NotRunning;
}

}  // namespace boot_shell
