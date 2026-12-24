// uses-cert: stamp-file GOLD F3A5-044F-9B9B-8524
/// @file
/// Port through which the fs task writes one file as a stream.
#pragma once

#include <cstdint>
#include <expected>
#include <span>

#include "core/quantity.hpp"
#include "storage/file_types.hpp"

namespace storage {

/// Writes one file at a time into a temporary file and makes it the named
/// file only once it reads back whole. A reset or an abort leaves the old
/// file. Only the fs task calls it; nothing is written during an update.
// uses-cert: stamp GOLD 6E7A-59A5-7EA4-F021
class IFileWriter {
public:
    /// Implementations are released through this interface.
    virtual ~IFileWriter() = default;

    /// Opens the temporary file of name for exactly total bytes. Refused
    /// with OtaRunning during an update, and while another file is open.
    [[nodiscard]] virtual std::expected<void, FsFileError> begin(
        const FileName& name, core::Size<core::bytes> total) = 0;

    /// Adds the bytes; more than total in all is TooLarge.
    [[nodiscard]] virtual std::expected<void, FsFileError> append(
        std::span<const std::uint8_t> data) = 0;

    /// Syncs, reads the temporary file back against the CRC-32 of what was
    /// appended, and renames it over the named file. Any failure drops the
    /// temporary file; a mismatch is VerifyFailed.
    [[nodiscard]] virtual std::expected<void, FsFileError> commit() = 0;

    /// Drops the temporary file. Never fails; nothing open does nothing.
    virtual void abort() noexcept = 0;

protected:
    IFileWriter() = default;
    IFileWriter(const IFileWriter&) = delete;
    IFileWriter& operator=(const IFileWriter&) = delete;
};

}  // namespace storage
