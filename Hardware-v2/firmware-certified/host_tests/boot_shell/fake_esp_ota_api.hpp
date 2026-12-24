// uses-cert: stamp-file GOLD 67CA-FADA-2FC1-F791
/// @file
/// Fake OTA seam of the boot-shell tests. It answers from a FakeFlash, and
/// every failure and every call is recorded in fields the tests set or read.
#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <span>

#include "boot_shell/esp_image_state_api.hpp"
#include "boot_shell/esp_ota_api.hpp"
#include "boot_shell/esp_values.hpp"
#include "fake_flash.hpp"
#include "shell_test_constants.hpp"

namespace boot_shell_test {

/// Failures the fake returns for the calls that read the partitions.
// uses-cert: stamp GOLD D3D5-57E8-3D20-2933
struct PartitionFaults {
    /// Code returned by describePartition.
    boot_shell::EspCode describe = boot_shell::kEspOk;

    /// Code returned by readPartition.
    boot_shell::EspCode read = boot_shell::kEspOk;

    /// Code returned by runningImageState.
    boot_shell::EspCode imageState = boot_shell::kEspOk;
};

/// Failures the fake returns for the calls that write or change the board.
// uses-cert: stamp GOLD B1A2-EB77-5FDB-CD1A
struct WriteFaults {
    /// Code returned by beginSequentialWrite.
    boot_shell::EspCode begin = boot_shell::kEspOk;

    /// Code returned by writeBlock.
    boot_shell::EspCode write = boot_shell::kEspOk;

    /// Code returned by endWrite.
    boot_shell::EspCode end = boot_shell::kEspOk;

    /// Code returned by setBootPartition.
    boot_shell::EspCode setBoot = boot_shell::kEspOk;

    /// Code returned by markRunningValid.
    boot_shell::EspCode markValid = boot_shell::kEspOk;

    /// Code returned by markRunningInvalidAndReboot.
    boot_shell::EspCode markInvalid = boot_shell::kEspOk;
};

/// How often each call was made, and which partition boot was set to.
// uses-cert: stamp GOLD DD54-B1A9-70F1-FE7D
struct OtaCalls {
    /// Calls to beginSequentialWrite.
    int begins = 0;

    /// Calls to endWrite.
    int ends = 0;

    /// Calls to abortWrite.
    int aborts = 0;

    /// Calls to setBootPartition.
    int setBoots = 0;

    /// Calls to markRunningValid.
    int markValids = 0;

    /// Calls to markRunningInvalidAndReboot.
    int markInvalids = 0;
};

/// Everything the tests set and read on the fake OTA seam.
// uses-cert: stamp GOLD CF9E-F343-2649-D1D2
struct OtaState {
    /// Failures of the partition reads.
    PartitionFaults partitionFaults;

    /// Failures of the writes and of the board changes.
    WriteFaults writeFaults;

    /// Call counters.
    OtaCalls calls;

    /// Partition given to the last setBootPartition.
    boot_shell::PartitionRef lastBootTarget = boot_shell::kNoPartitionRef;

    /// Image state code that runningImageState returns when it succeeds.
    boot_shell::EspCode runningImage = kEspOtaImgValid;

    /// Called after a successful readPartition has filled its block, with
    /// the partition and offset read. Empty unless a test sets it.
    std::function<void(boot_shell::PartitionRef, std::size_t)> afterRead;
};

/// Image state of the running firmware, read from the OTA state the fake
/// owns. It is a base of the fake, so that the fake keeps within its size.
// uses-cert: stamp GOLD BA50-CFBD-687D-8208
class FakeImageState : public boot_shell::IEspImageStateApi {
public:
    /// Reads the state the owner keeps; the owner outlives the reads.
    explicit FakeImageState(const OtaState& state) noexcept;

    /// Image state code the owner set, or the read failure it set.
    [[nodiscard]] boot_shell::EspResult<boot_shell::EspCode>
    runningImageState() const override;

private:
    const OtaState& state_;
};

/// OTA seam backed by a FakeFlash. Writes go into the flash bytes, so a test
/// can see every byte that reached a partition.
// uses-cert: stamp GOLD 732F-8366-F4C3-FF54
class FakeEspOtaApi final : public boot_shell::IEspOtaApi,
                            public FakeImageState {
public:
    /// Answers from the flash, with the given running subtype.
    FakeEspOtaApi(FakeFlash& flash, std::uint8_t running) noexcept;

    /// Failures and call counters of this fake, set and read by the tests.
    OtaState state;

    /// Partition of the application subtype given, or no partition.
    [[nodiscard]] boot_shell::PartitionRef findOtaPartition(
        std::uint8_t subtype) const override;

    /// Result of reading the application description of the partition.
    [[nodiscard]] boot_shell::EspCode describePartition(
        boot_shell::PartitionRef partition) const override;

    /// Reads the bytes of the partition, starting at offset, into out.
    [[nodiscard]] boot_shell::EspCode readPartition(
        boot_shell::PartitionRef partition, std::size_t offset,
        std::span<std::uint8_t> out) const override;

    /// Subtype of the partition the running firmware was started from.
    [[nodiscard]] std::uint8_t runningSubtype() const override;

    /// Opens a sequential OTA write into the partition.
    [[nodiscard]] boot_shell::EspResult<boot_shell::OtaSessionId>
    beginSequentialWrite(boot_shell::PartitionRef partition) override;

    /// Appends a block to an OTA write session.
    [[nodiscard]] boot_shell::EspResult<void> writeBlock(
        boot_shell::OtaSessionId session,
        std::span<const std::uint8_t> block) override;

    /// Closes an OTA write session once every byte has been written.
    [[nodiscard]] boot_shell::EspResult<void> endWrite(
        boot_shell::OtaSessionId session) override;

    /// Discards an OTA write session without making its image bootable.
    void abortWrite(boot_shell::OtaSessionId session) override;

    /// Makes the partition the one the board boots next.
    [[nodiscard]] boot_shell::EspResult<void> setBootPartition(
        boot_shell::PartitionRef partition) override;

    /// Marks the running image valid and cancels its rollback.
    [[nodiscard]] boot_shell::EspResult<void> markRunningValid() override;

    /// Marks the running image invalid, rolls back and reboots.
    [[nodiscard]] boot_shell::EspResult<void> markRunningInvalidAndReboot()
        override;

private:
    FakeFlash& flash_;
    std::uint8_t running_;
};

}  // namespace boot_shell_test
