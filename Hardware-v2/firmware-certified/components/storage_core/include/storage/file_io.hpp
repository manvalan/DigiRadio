// uses-cert: stamp-file GOLD 338F-270B-0DA3-5D2C
/// @file
/// Seam to the raw files of the mounted volume.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <span>

#include "core/quantity.hpp"
#include "storage/file_types.hpp"

namespace storage {

/// Raw operations on the files. One task at a time may use it.
// uses-cert: stamp GOLD C433-EB46-3F58-A409
class IFileIo {
public:
    /// Implementations are released through this interface.
    virtual ~IFileIo() = default;

    /// Size of the file, or nothing when there is none.
    [[nodiscard]] virtual std::expected<
        std::optional<core::Size<core::bytes>>, FsFileError>
    size(const FileName& name) const = 0;

    /// Fills out from offset on and returns the bytes read.
    [[nodiscard]] virtual std::expected<core::Size<core::bytes>, FsFileError>
    readAt(const FileName& name, core::Size<core::bytes> offset,
           std::span<std::uint8_t> out) const = 0;

    /// Writes data into the temporary file of name and syncs it.
    [[nodiscard]] virtual std::expected<void, FsFileError> writeTemp(
        const FileName& name, std::span<const std::uint8_t> data) = 0;

    /// Renames the temporary file over name, atomically.
    [[nodiscard]] virtual std::expected<void, FsFileError> commitTemp(
        const FileName& name) = 0;

    /// Removes the file.
    [[nodiscard]] virtual std::expected<void, FsFileError> remove(
        const FileName& name) = 0;

    /// Files held, temporary ones not counted.
    [[nodiscard]] virtual std::expected<FileCount, FsFileError> fileCount()
        const = 0;

    /// Removes the temporary files that a reset left behind.
    [[nodiscard]] virtual std::expected<void, FsFileError>
    removeLeftovers() = 0;
};

}  // namespace storage
