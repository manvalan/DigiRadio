// uses-cert: stamp-file GOLD 27D6-A44D-CF73-9D73
/// @file
/// ESP-IDF implementation of the OTA seam. Each method forwards one call.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "boot_shell/esp_image_state_api.hpp"
#include "boot_shell/esp_ota_api.hpp"

namespace boot_shell {

/// Forwards every OTA and partition call to ESP-IDF. Compiled for the target
/// only.
// uses-cert: stamp GOLD 35EB-10E2-AC75-E085
class IdfOtaApi final : public IEspOtaApi, public IEspImageStateApi {
public:
    /// Partition of the application subtype given, or kNoPartitionRef.
    [[nodiscard]] PartitionRef findOtaPartition(
        std::uint8_t subtype) const override;

    /// Result of reading the application description of the partition.
    [[nodiscard]] EspCode describePartition(
        PartitionRef partition) const override;

    /// Reads the bytes of the partition, starting at offset, into out.
    [[nodiscard]] EspCode readPartition(
        PartitionRef partition, std::size_t offset,
        std::span<std::uint8_t> out) const override;

    /// Subtype of the partition the running firmware was started from.
    [[nodiscard]] std::uint8_t runningSubtype() const override;

    /// Opens a sequential OTA write into the partition.
    [[nodiscard]] EspResult<OtaSessionId> beginSequentialWrite(
        PartitionRef partition) override;

    /// Appends a block to an OTA write session.
    [[nodiscard]] EspResult<void> writeBlock(
        OtaSessionId session, std::span<const std::uint8_t> block) override;

    /// Closes an OTA write session once every byte has been written.
    [[nodiscard]] EspResult<void> endWrite(OtaSessionId session) override;

    /// Discards an OTA write session without making its image bootable.
    void abortWrite(OtaSessionId session) override;

    /// Makes the partition the one the board boots next.
    [[nodiscard]] EspResult<void> setBootPartition(
        PartitionRef partition) override;

    /// Marks the running image valid and cancels its rollback.
    [[nodiscard]] EspResult<void> markRunningValid() override;

    /// Marks the running image invalid, rolls back and reboots.
    [[nodiscard]] EspResult<void> markRunningInvalidAndReboot() override;

    /// Image state code of the running firmware, read without any change.
    [[nodiscard]] EspResult<EspCode> runningImageState() const override;
};

}  // namespace boot_shell
