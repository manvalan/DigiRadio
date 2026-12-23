// uses-cert: stamp-file GOLD 015F-6A87-8FC3-9FC2
/// @file
/// Seam over the ESP-IDF calls on an external flash.
#pragma once

#include "core/flash_region.hpp"
#include "core/quantity.hpp"
#include "platform/platform_error.hpp"
#include "storage/flash_attach.hpp"
#include "storage/jedec_id.hpp"

namespace storage_shell {

/// One external flash device on the bus of U3.
// uses-cert: stamp GOLD 8983-FF18-24D5-3D8F
class IEspFlashApi {
public:
    /// Implementations are released through this interface.
    virtual ~IEspFlashApi() = default;

    /// Adds the device to the bus, clocked at most at clock.
    [[nodiscard]] virtual platform::PlatformStatus add(
        core::Frequency<core::Hz> clock) = 0;

    /// Initialises the driver of the added device.
    [[nodiscard]] virtual platform::PlatformStatus init() = 0;

    /// The JEDEC ID that the driver reads; fails while no device is added.
    [[nodiscard]] virtual platform::PlatformResult<storage::JedecId>
    readId() = 0;

    /// Registers a region of the added device as a LittleFS partition.
    [[nodiscard]] virtual platform::PlatformResult<storage::PartitionHandle>
    registerPartition(const core::FlashRegion& region,
                      const storage::PartitionLabel& label) = 0;

    /// Takes the device off the bus.
    virtual void remove() = 0;
};

}  // namespace storage_shell
