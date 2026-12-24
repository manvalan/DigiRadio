// uses-cert: stamp-file GOLD 23B8-172E-C571-B45A
/// @file
/// Seam over the ESP-IDF OTA and partition calls. Each method forwards one
/// ESP-IDF call; the logic that decides what to call lives in the classes
/// that receive this interface.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "boot_shell/esp_values.hpp"

namespace boot_shell {

/// Access to the OTA slots of the flash and to the OTA state of the board.
/// Only the classes of the shell call the write and the mark methods.
// uses-cert: stamp GOLD FBCC-F121-9BC9-1D1C
class IEspOtaApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspOtaApi() = default;

    /// Partition of the application subtype given, or kNoPartitionRef.
    [[nodiscard]] virtual PartitionRef findOtaPartition(
        std::uint8_t subtype) const = 0;

    /// Result of reading the application description of the partition.
    [[nodiscard]] virtual EspCode describePartition(
        PartitionRef partition) const = 0;

    /// Reads the bytes of the partition, starting at offset, into out.
    [[nodiscard]] virtual EspCode readPartition(
        PartitionRef partition, std::size_t offset,
        std::span<std::uint8_t> out) const = 0;

    /// Subtype of the partition the running firmware was started from.
    [[nodiscard]] virtual std::uint8_t runningSubtype() const = 0;

    /// Opens a sequential OTA write into the partition.
    [[nodiscard]] virtual EspResult<OtaSessionId> beginSequentialWrite(
        PartitionRef partition) = 0;

    /// Appends a block to an OTA write session.
    [[nodiscard]] virtual EspResult<void> writeBlock(
        OtaSessionId session, std::span<const std::uint8_t> block) = 0;

    /// Closes an OTA write session once every byte has been written.
    [[nodiscard]] virtual EspResult<void> endWrite(OtaSessionId session) = 0;

    /// Discards an OTA write session without making its image bootable.
    virtual void abortWrite(OtaSessionId session) = 0;

    /// Makes the partition the one the board boots next.
    [[nodiscard]] virtual EspResult<void> setBootPartition(
        PartitionRef partition) = 0;

    /// Marks the running image valid and cancels its rollback.
    [[nodiscard]] virtual EspResult<void> markRunningValid() = 0;

    /// Marks the running image invalid, rolls back and reboots. The call
    /// returns only when it fails.
    [[nodiscard]] virtual EspResult<void> markRunningInvalidAndReboot() = 0;

};

}  // namespace boot_shell
