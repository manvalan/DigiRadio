// uses-cert: stamp-file GOLD A2F9-4BB4-B8D3-171C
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

// uses-cert: stamp GOLD EA29-E570-7D24-8417
IdfSlotTable::IdfSlotTable(IEspOtaApi& ota) noexcept
    : ota_(ota), scanner_(), buffer_{}
{
}

// uses-cert: stamp GOLD F904-5832-D05E-1C37
std::expected<boot::SlotInfo, boot::SlotError> IdfSlotTable::describe(
    std::uint8_t index)
{
    const auto content = classify(index);
    if (!content) {
        return std::unexpected(content.error());
    }
    return boot::SlotInfo::create(index, *content, runningStateOf(index));
}

// uses-cert: stamp GOLD C60C-01D4-DB28-3BDE
std::uint8_t IdfSlotTable::runningIndex() const
{
    return slotOfSubtype(ota_.runningSubtype());
}

// uses-cert: stamp GOLD E75A-DA6A-5F6F-4520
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

// uses-cert: stamp GOLD 400E-72D0-A6AE-9C9E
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

// uses-cert: stamp GOLD 32F2-6AF5-7E33-2FE7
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

// uses-cert: stamp GOLD 284A-DF7F-8629-7DD1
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

// uses-cert: stamp GOLD 65C6-FAF8-E3EC-BF83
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

// uses-cert: stamp GOLD 279B-FAEA-D59D-435C
std::span<std::uint8_t> IdfSlotTable::blockAt(std::size_t offset) noexcept
{
    const std::size_t remaining = boot::kScanLimitBytes - offset;
    const std::size_t length = std::min(boot::kScanChunkBytes, remaining);
    return std::span<std::uint8_t>(buffer_.data(), length);
}

// uses-cert: stamp GOLD 05E8-35B0-2684-72C8
boot::RunningState IdfSlotTable::runningStateOf(std::uint8_t index) const
{
    return runningIndex() == index ? boot::RunningState::Running
                                   : boot::RunningState::NotRunning;
}

}  // namespace boot_shell
