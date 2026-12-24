// uses-cert: stamp-file GOLD 0112-D465-3600-5B7A
/// @file
/// IFileReader of the mounted volume, behind the lock of the service.
#pragma once

#include "storage/file_io.hpp"
#include "storage/file_reader.hpp"
#include "storage/fs_access.hpp"

namespace storage {

/// Reads the files block by block under the lock of the volume. While a
/// format runs, or no volume is mounted, it answers NotMounted at once.
// uses-cert: stamp GOLD FC26-0A7F-1135-F813
class FsFileReader final : public IFileReader {
public:
    /// Both must outlive the reader.
    // uses-cert: stamp GOLD 6396-E2A1-FCF5-9C65
    FsFileReader(const FsAccess& access, const IFileIo& io) noexcept
        : access_{access}, io_{io}
    {
    }

    [[nodiscard]] std::expected<std::optional<core::Size<core::bytes>>,
                                FsFileError>
    size(const FileName& name) const override;

    [[nodiscard]] std::expected<core::Size<core::bytes>, FsFileError> readAt(
        const FileName& name, core::Size<core::bytes> offset,
        std::span<std::uint8_t> out) const override;

private:
    const FsAccess& access_;
    const IFileIo& io_;
};

}  // namespace storage
