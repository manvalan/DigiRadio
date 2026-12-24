// uses-cert: stamp-file GOLD FF6E-0ADC-2926-2F1B
/// @file
/// The temporary file of the stream writer, through stdio and the virtual
/// filesystem.
#pragma once

#include <optional>
#include <string>
#include <utility>

#include "storage/temp_file.hpp"
#include "storage_shell/posix_stream.hpp"

namespace storage_shell {

/// ITempFile in one directory, next to the files of PosixFileIo.
// uses-cert: stamp GOLD B905-AFEF-2554-C119
class PosixTempFile final : public storage::ITempFile {
public:
    /// Keeps the temporary file directly in root.
    // uses-cert: stamp GOLD ECEF-70F0-BB5A-798A
    explicit PosixTempFile(std::string root) : root_{std::move(root)} {}

    [[nodiscard]] std::expected<void, storage::FsFileError> begin(
        const storage::FileName& name) override;

    [[nodiscard]] std::expected<void, storage::FsFileError> append(
        std::span<const std::uint8_t> data) override;

    [[nodiscard]] std::expected<void, storage::FsFileError> sync() override;

    [[nodiscard]] std::expected<core::Size<core::bytes>, storage::FsFileError>
    readAt(core::Size<core::bytes> offset,
           std::span<std::uint8_t> out) const override;

    [[nodiscard]] std::expected<void, storage::FsFileError> commit() override;

    void abort() noexcept override;

private:
    std::string root_;
    std::optional<storage::FileName> name_;
    Stream stream_;
};

}  // namespace storage_shell
