// uses-cert: stamp-file GOLD 328B-4592-DD69-849F
/// @file
/// Port to the one temporary file that the stream writer fills.
#pragma once

#include <cstdint>
#include <expected>
#include <span>

#include "core/quantity.hpp"
#include "storage/file_types.hpp"

namespace storage {

/// The temporary file of one name at a time, renamed over the name only
/// on commit. One task at a time may use it.
// uses-cert: stamp GOLD 6151-A1F1-E71A-7C72
class ITempFile {
public:
    /// Implementations are released through this interface.
    virtual ~ITempFile() = default;

    /// Opens the temporary file of name, empty. Another one still open is
    /// dropped first.
    [[nodiscard]] virtual std::expected<void, FsFileError> begin(
        const FileName& name) = 0;

    /// Adds data at the end of the open file.
    [[nodiscard]] virtual std::expected<void, FsFileError> append(
        std::span<const std::uint8_t> data) = 0;

    /// Makes what was appended reach the volume.
    [[nodiscard]] virtual std::expected<void, FsFileError> sync() = 0;

    /// Fills out with the synced bytes from offset on; returns how many.
    [[nodiscard]] virtual std::expected<core::Size<core::bytes>, FsFileError>
    readAt(core::Size<core::bytes> offset,
           std::span<std::uint8_t> out) const = 0;

    /// Closes the file and renames it over its name, atomically.
    [[nodiscard]] virtual std::expected<void, FsFileError> commit() = 0;

    /// Closes and removes the open file. Never fails; none open does
    /// nothing.
    virtual void abort() noexcept = 0;

protected:
    ITempFile() = default;
    ITempFile(const ITempFile&) = delete;
    ITempFile& operator=(const ITempFile&) = delete;
};

}  // namespace storage
