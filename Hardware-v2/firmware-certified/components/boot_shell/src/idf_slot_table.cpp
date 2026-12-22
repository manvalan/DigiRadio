// uses-cert: stamp-file GOLD 151B-1BAF-DC26-64CD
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

// uses-cert: stamp GOLD D515-E62F-34DC-D0D5
IdfSlotTable::IdfSlotTable(IEspOtaApi& ota) noexcept
    : ota_(ota), scanner_(), buffer_{}, mutex_()
{
}

// uses-cert: stamp GOLD 1819-84CC-DD8B-2483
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

// uses-cert: stamp GOLD 3D61-36F9-100A-F2E8
boot::SlotNumber IdfSlotTable::runningIndex() const
{
    return boot::SlotNumber{slotOfSubtype(ota_.runningSubtype())};
}

// uses-cert: stamp GOLD FF9E-468A-0C43-30F3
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

// uses-cert: stamp GOLD 6F33-0A47-1336-2F1A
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

// uses-cert: stamp GOLD 8871-99B9-3D58-9ACB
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

// uses-cert: stamp GOLD 540C-2E90-345A-8694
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

// uses-cert: stamp GOLD 2935-7199-ABDD-B258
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

// uses-cert: stamp GOLD A5D5-AC87-67B4-52C6
std::span<std::uint8_t> IdfSlotTable::blockAt(std::size_t offset) noexcept
{
    const std::size_t remaining = boot::kScanLimitBytes - offset;
    const std::size_t length = std::min(boot::kScanChunkBytes, remaining);
    return std::span<std::uint8_t>(buffer_.data(), length);
}

// uses-cert: stamp GOLD 76A6-BAF8-C963-E474
boot::RunningState IdfSlotTable::runningStateOf(std::uint8_t index) const
{
    return runningIndex().value() == index ? boot::RunningState::Running
                                   : boot::RunningState::NotRunning;
}

}  // namespace boot_shell
