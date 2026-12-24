// uses-cert: stamp-file GOLD 3D8E-5A8D-D4DE-0F0B
/// @file
/// The esp_blockdev of U3 that esp_littlefs mounts. Target only.
#pragma once

#include "esp_blockdev.h"

#include "storage_shell/u3_block_ops.hpp"

namespace storage_shell {

/// An esp_blockdev whose read, write and erase are U3BlockOps. It has no
/// release: the composition owns it for as long as the firmware runs.
// uses-cert: stamp GOLD 1975-0FEE-A00B-5C7E
class U3BlockDevice {
public:
    /// The operations must outlive the device.
    explicit U3BlockDevice(U3BlockOps& ops) noexcept;

    /// The handle esp_littlefs takes in conf.blockdev.
    // uses-cert: stamp GOLD ADC7-3D4A-DCD2-ADB6
    [[nodiscard]] esp_blockdev_handle_t blockdev() noexcept { return &device_; }

    /// A copy would hand esp_littlefs a second device on the same part.
    U3BlockDevice(const U3BlockDevice&) = delete;
    /// Nor is one copied over another.
    U3BlockDevice& operator=(const U3BlockDevice&) = delete;

private:
    esp_blockdev_t device_{};
};

}  // namespace storage_shell
