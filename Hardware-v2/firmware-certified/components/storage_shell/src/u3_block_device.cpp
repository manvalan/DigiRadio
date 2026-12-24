// uses-cert: stamp-file GOLD 1C13-CD99-98B4-A276
/// @file
/// The esp_blockdev of U3. Target only.

#include "storage_shell/u3_block_device.hpp"

#include "esp_err.h"

#include "storage/fs_region.hpp"
#include "storage_shell/u3_block_constants.hpp"

namespace storage_shell {

namespace {

/// The operations behind a handle.
// uses-cert: stamp GOLD 8912-748C-CB36-E986
U3BlockOps& opsOf(esp_blockdev_handle_t device)
{
    return *static_cast<U3BlockOps*>(device->ctx);
}

/// The ESP-IDF code of a platform status.
// uses-cert: stamp GOLD 1595-DEF8-8B1F-DDB6
esp_err_t codeOf(const platform::PlatformStatus& status)
{
    if (status) {
        return ESP_OK;
    }
    switch (status.error()) {
    case platform::PlatformError::BadArgument:
        return ESP_ERR_INVALID_ARG;
    case platform::PlatformError::Timeout:
        return ESP_ERR_TIMEOUT;
    case platform::PlatformError::OtaInProgress:
        return ESP_ERR_INVALID_STATE;
    default:
        return ESP_FAIL;
    }
}

/// Read of esp_blockdev.
// uses-cert: stamp GOLD 8203-035A-7630-EA2A
// uses-cert: ignore[CTF-006] firma fissata da esp_blockdev_ops_t di ESP-IDF
esp_err_t readOp(esp_blockdev_handle_t device, std::uint8_t* out,
                 std::size_t room, std::uint64_t address, std::size_t length)
{
    if (out == nullptr || length > room) {
        return ESP_ERR_INVALID_ARG;
    }
    return codeOf(opsOf(device).read(address, std::span{out, length}));
}

/// Write of esp_blockdev.
// uses-cert: stamp GOLD C8F4-9D4B-EFAA-DA35
esp_err_t writeOp(esp_blockdev_handle_t device, const std::uint8_t* data,
                  std::uint64_t address, std::size_t length)
{
    if (data == nullptr) {
        return ESP_ERR_INVALID_ARG;
    }
    return codeOf(opsOf(device).write(address, std::span{data, length}));
}

/// Erase of esp_blockdev.
// uses-cert: stamp GOLD 366F-B0AA-3012-BAF1
esp_err_t eraseOp(esp_blockdev_handle_t device, std::uint64_t address,
                  std::size_t length)
{
    return codeOf(opsOf(device).erase(address, length));
}

/// Sync of esp_blockdev: every write has already read back.
// uses-cert: stamp GOLD 3AEB-CD80-5342-5BF7
esp_err_t syncOp(esp_blockdev_handle_t /*device*/)
{
    return ESP_OK;
}

/// The function table of every U3 device.
constexpr esp_blockdev_ops_t kU3BlockOps{.read = readOp,
                                         .write = writeOp,
                                         .erase = eraseOp,
                                         .sync = syncOp,
                                         .ioctl = nullptr,
                                         .release = nullptr};

}  // namespace

// uses-cert: stamp GOLD 1E26-6237-530D-A223
U3BlockDevice::U3BlockDevice(U3BlockOps& ops) noexcept
{
    device_.ctx = &ops;
    ESP_BLOCKDEV_FLAGS_INST_CONFIG_DEFAULT(device_.device_flags);
    device_.geometry.disk_size =
        static_cast<std::uint64_t>(storage::kU3FsRegion.length().value());
    device_.geometry.read_size = kBlockReadBytes;
    device_.geometry.write_size = kBlockWriteBytes;
    device_.geometry.erase_size = kBlockEraseBytes;
    device_.ops = &kU3BlockOps;
}

}  // namespace storage_shell
