// uses-cert: stamp-file GOLD E37E-1F28-52D9-1A25
/// @file
/// The esp_blockdev of U3. Target only.

#include "storage_shell/u3_block_device.hpp"

#include "esp_err.h"

#include "storage/fs_region.hpp"
#include "storage_shell/u3_block_constants.hpp"

namespace storage_shell {

namespace {

/// The operations behind a handle.
// uses-cert: stamp GOLD 8829-B268-F647-F1CF
U3BlockOps& opsOf(esp_blockdev_handle_t device)
{
    return *static_cast<U3BlockOps*>(device->ctx);
}

/// The ESP-IDF code of a platform status.
// uses-cert: stamp GOLD B3DC-88C8-13FF-A99D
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

/// A read that esp_blockdev asks for, in one value.
// uses-cert: stamp GOLD 10B4-6EA8-7582-A0EB
struct BlockRead {
    /// Where the bytes go.
    std::uint8_t* out;
    /// How many bytes out holds.
    std::size_t room;
    /// The first byte of the device.
    std::uint64_t address;
    /// How many bytes are asked.
    std::size_t length;
};

/// The read, refused when the buffer is missing or does not hold it.
// uses-cert: stamp GOLD 98D3-0FD2-DDB1-E213
esp_err_t readBlock(U3BlockOps& ops, const BlockRead& read)
{
    if (read.out == nullptr || read.length > read.room) {
        return ESP_ERR_INVALID_ARG;
    }
    return codeOf(
        ops.read(read.address, std::span{read.out, read.length}));
}

/// Read of esp_blockdev: it only gathers the arguments.
// uses-cert: stamp GOLD 414F-7B28-FE42-4A10
// uses-cert: external-signature[esp_blockdev_ops_t::read] ESP-IDF 6.1
esp_err_t readOp(esp_blockdev_handle_t device, std::uint8_t* out,
                 std::size_t room, std::uint64_t address, std::size_t length)
{
    return readBlock(opsOf(device), BlockRead{.out = out, .room = room,
                                              .address = address,
                                              .length = length});
}

/// Write of esp_blockdev.
// uses-cert: stamp GOLD B4AF-2C2E-017B-E3EB
esp_err_t writeOp(esp_blockdev_handle_t device, const std::uint8_t* data,
                  std::uint64_t address, std::size_t length)
{
    if (data == nullptr) {
        return ESP_ERR_INVALID_ARG;
    }
    return codeOf(opsOf(device).write(address, std::span{data, length}));
}

/// Erase of esp_blockdev.
// uses-cert: stamp GOLD D9D3-54D8-4E21-3FD5
esp_err_t eraseOp(esp_blockdev_handle_t device, std::uint64_t address,
                  std::size_t length)
{
    return codeOf(opsOf(device).erase(address, length));
}

/// Sync of esp_blockdev: every write has already read back.
// uses-cert: stamp GOLD 999F-AD9B-2F52-E3A3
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

// uses-cert: stamp GOLD AFBB-2F09-D4F4-B5C3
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
