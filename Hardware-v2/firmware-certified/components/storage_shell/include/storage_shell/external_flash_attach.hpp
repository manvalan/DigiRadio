// uses-cert: stamp-file GOLD 8352-9EFE-B927-4DD0
/// @file
/// Hands U3 over to esp_flash and registers it, after the probe.
#pragma once

#include <optional>

#include "storage/flash_attach.hpp"
#include "storage_shell/esp_flash_api.hpp"

namespace storage_shell {

/// IFlashAttach for U3. Before the first attach the device that probed U3
/// must be off the bus: the chip select has one owner at a time.
// uses-cert: stamp GOLD 0FC6-2F62-F674-D006
class ExternalFlashAttach final : public storage::IFlashAttach {
public:
    /// Uses the calls, which must outlive this object.
    // uses-cert: stamp GOLD 73F1-64DF-C118-F87F
    explicit ExternalFlashAttach(IEspFlashApi& flash) noexcept
        : flash_{flash}
    {
    }

    [[nodiscard]] platform::PlatformResult<storage::PartitionHandle> attach(
        const storage::JedecId& probed) override;

private:
    /// Brings the device up, checks it and keeps its partition. The device
    /// leaves the bus again on a failure.
    [[nodiscard]] platform::PlatformStatus takeOver(
        const storage::JedecId& probed);

    /// Adds the device at the fastest clock at which it initialises.
    [[nodiscard]] platform::PlatformStatus bringUp();

    /// Checks the ID and registers the region of the added device.
    [[nodiscard]] platform::PlatformResult<storage::PartitionHandle>
    registerChecked(const storage::JedecId& probed);

    IEspFlashApi& flash_;
    std::optional<storage::PartitionHandle> partition_;
};

}  // namespace storage_shell
