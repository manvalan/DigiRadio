// uses-cert: stamp-file GOLD 1026-37BE-4B4B-A384
/// @file
/// The files of the mounted volume through stdio and the virtual filesystem.
#pragma once

#include <string>
#include <utility>

#include "storage/file_io.hpp"

namespace storage_shell {

/// IFileIo on one directory. It creates the directory only to write.
// uses-cert: stamp GOLD 5050-461C-1125-FD08
class PosixFileIo final : public storage::IFileIo {
public:
    /// Keeps the files directly in root.
    // uses-cert: stamp GOLD 0B2F-9998-6010-FCAD
    explicit PosixFileIo(std::string root) : root_{std::move(root)} {}

    [[nodiscard]] std::expected<std::optional<core::Size<core::bytes>>,
                                storage::FsFileError>
    size(const storage::FileName& name) const override;

    [[nodiscard]] std::expected<core::Size<core::bytes>, storage::FsFileError>
    readAt(const storage::FileName& name, core::Size<core::bytes> offset,
           std::span<std::uint8_t> out) const override;

    [[nodiscard]] std::expected<void, storage::FsFileError> writeTemp(
        const storage::FileName& name,
        std::span<const std::uint8_t> data) override;

    [[nodiscard]] std::expected<void, storage::FsFileError> commitTemp(
        const storage::FileName& name) override;

    [[nodiscard]] std::expected<void, storage::FsFileError> remove(
        const storage::FileName& name) override;

    [[nodiscard]] std::expected<storage::FileCount, storage::FsFileError>
    fileCount() const override;

    [[nodiscard]] std::expected<void, storage::FsFileError> removeLeftovers()
        override;

private:
    /// Full path of the file.
    [[nodiscard]] std::string pathOf(const storage::FileName& name) const;

    /// Full path of the temporary file of name.
    [[nodiscard]] std::string tempPathOf(const storage::FileName& name) const;

    std::string root_;
};

}  // namespace storage_shell
