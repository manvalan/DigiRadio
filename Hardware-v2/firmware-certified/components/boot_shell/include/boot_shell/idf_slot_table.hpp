// uses-cert: stamp-file GOLD 35D0-3CEE-0446-8FDA
/// @file
/// Description of the OTA slots, read from the flash through the OTA seam.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>

#include "boot/safe_image_scanner.hpp"
#include "boot/safe_marker_constants.hpp"
#include "boot/slot_info.hpp"
#include "boot/slot_table.hpp"
#include "boot_shell/esp_ota_api.hpp"

namespace boot_shell {

/// Reads each OTA slot in blocks, looks for the safe marker and reports what
/// the slot holds. Only reads: it never writes or erases a slot.
// uses-cert: stamp GOLD 9E5E-64E2-A1EE-E160
class IdfSlotTable final : public boot::ISlotTable {
public:
    /// Describes the slots through the given OTA seam, which must outlive
    /// the table.
    explicit IdfSlotTable(IEspOtaApi& ota) noexcept;

    /// Reads the slot with the given index and describes what it holds.
    [[nodiscard]] std::expected<boot::SlotInfo, boot::SlotError> describe(
        boot::SlotNumber number) override;

    /// Index of the slot the running firmware was started from.
    [[nodiscard]] boot::SlotNumber runningIndex() const override;

private:
    [[nodiscard]] std::expected<boot::SlotContent, boot::SlotError> classify(
        std::uint8_t index);
    [[nodiscard]] std::expected<boot::SlotContent, boot::SlotError> contentOf(
        PartitionRef partition);
    [[nodiscard]] std::expected<boot::SlotContent, boot::SlotError> scanSlot(
        PartitionRef partition);
    [[nodiscard]] std::expected<void, boot::SlotError> scanBlocks(
        PartitionRef partition);
    [[nodiscard]] std::expected<void, boot::SlotError> scanBlock(
        PartitionRef partition, std::size_t offset);
    [[nodiscard]] std::span<std::uint8_t> blockAt(std::size_t offset) noexcept;
    [[nodiscard]] boot::RunningState runningStateOf(std::uint8_t index) const;

    IEspOtaApi& ota_;
    boot::SafeImageScanner scanner_;
    std::array<std::uint8_t, boot::kScanChunkBytes> buffer_;
};

}  // namespace boot_shell
