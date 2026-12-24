// uses-cert: stamp-file GOLD 85B4-080D-051B-F6B9
/// @file
/// Port through which any task reads a file block by block.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <span>

#include "core/quantity.hpp"
#include "storage/file_types.hpp"

namespace storage {

/// Reads files of the mounted volume in blocks of the caller's size, so a
/// file may be larger than any buffer. Safe between tasks; while a format
/// runs every call answers NotMounted at once.
// uses-cert: stamp GOLD 15EE-C5DC-7D7E-4889
class IFileReader {
public:
    /// Implementations are released through this interface.
    virtual ~IFileReader() = default;

    /// The size of the file, or nothing when there is no such file.
    [[nodiscard]] virtual std::expected<std::optional<core::Size<core::bytes>>,
                                        FsFileError>
    size(const FileName& name) const = 0;

    /// Copies the bytes from offset on into out and returns how many were
    /// copied: fewer than out holds only at the end of the file.
    [[nodiscard]] virtual std::expected<core::Size<core::bytes>, FsFileError>
    readAt(const FileName& name, core::Size<core::bytes> offset,
           std::span<std::uint8_t> out) const = 0;

protected:
    IFileReader() = default;
    IFileReader(const IFileReader&) = delete;
    IFileReader& operator=(const IFileReader&) = delete;
};

}  // namespace storage
