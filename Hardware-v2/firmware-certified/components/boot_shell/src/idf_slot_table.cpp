// uses-cert: stamp-file GOLD 0A68-B662-00DF-D8B5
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

// uses-cert: stamp GOLD 26B9-FF9C-C5EC-9559
IdfSlotTable::IdfSlotTable(IEspOtaApi& ota) noexcept
    : ota_(ota), scanner_(), buffer_{}, mutex_()
{
}

// uses-cert: stamp GOLD CFC0-FBB4-BA4F-B3AD
std::expected<boot::SlotInfo, boot::SlotError> IdfSlotTable::describe(
    std::uint8_t index)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    const auto content = classify(index);
    if (!content) {
        return std::unexpected(content.error());
    }
    return boot::SlotInfo::create(index, *content, runningStateOf(index));
}

// uses-cert: stamp GOLD 4C3A-EB97-9700-1AC7
std::uint8_t IdfSlotTable::runningIndex() const
{
    return slotOfSubtype(ota_.runningSubtype());
}

// uses-cert: stamp GOLD 49A7-B560-13E8-AA3E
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

// uses-cert: stamp GOLD 1399-CF89-7B2F-97CC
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

// uses-cert: stamp GOLD 4225-63B2-A7D0-4EAC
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

// uses-cert: stamp GOLD 2C22-3F75-58AF-242A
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

// uses-cert: stamp GOLD 9C67-AAA6-D0AC-9DC0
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

// uses-cert: stamp GOLD DAA4-6E57-1DF7-3FD9
std::span<std::uint8_t> IdfSlotTable::blockAt(std::size_t offset) noexcept
{
    const std::size_t remaining = boot::kScanLimitBytes - offset;
    const std::size_t length = std::min(boot::kScanChunkBytes, remaining);
    return std::span<std::uint8_t>(buffer_.data(), length);
}

// uses-cert: stamp GOLD 81CD-31E0-C63C-306A
boot::RunningState IdfSlotTable::runningStateOf(std::uint8_t index) const
{
    return runningIndex() == index ? boot::RunningState::Running
                                   : boot::RunningState::NotRunning;
}

}  // namespace boot_shell
