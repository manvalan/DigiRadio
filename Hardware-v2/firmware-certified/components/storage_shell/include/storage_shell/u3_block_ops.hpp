// uses-cert: stamp-file GOLD 9AB7-57F9-0D6E-3BD0
/// @file
/// The operations of the block device of U3, in its own addresses, cut into
/// the pages and sectors of IFlashIo. Writes and erases go through a write
/// session each, so the part is checked again before every one.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "platform/platform_error.hpp"
#include "storage/flash_io.hpp"
#include "storage/flash_session.hpp"

namespace storage_shell {

/// Read, write and erase as esp_littlefs asks for them, from byte 0 of
/// kU3FsRegion on.
// uses-cert: stamp GOLD 2C91-C0C0-1730-E086
class U3BlockOps {
public:
    /// Both must outlive the operations.
    // uses-cert: stamp GOLD 475E-F312-10F1-AB70
    U3BlockOps(storage::IFlashIo& io, storage::FlashSession& gate) noexcept
        : io_{io}, gate_{gate}
    {
    }

    /// Fills out from the address on.
    [[nodiscard]] platform::PlatformStatus read(
        std::uint64_t address, std::span<std::uint8_t> out);

    /// Programs whole pages from a page boundary on.
    [[nodiscard]] platform::PlatformStatus write(
        std::uint64_t address, std::span<const std::uint8_t> data);

    /// Erases whole sectors from a sector boundary on.
    [[nodiscard]] platform::PlatformStatus erase(std::uint64_t address,
                                                 std::size_t length);

private:
    /// A session, or why none opened, as a platform error.
    [[nodiscard]] platform::PlatformResult<storage::WriteSession> session();

    storage::IFlashIo& io_;
    storage::FlashSession& gate_;
};

/// The platform error that stands for a refused session.
[[nodiscard]] platform::PlatformError errorOf(
    storage::FlashRefusal refusal) noexcept;

}  // namespace storage_shell
