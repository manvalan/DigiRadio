// uses-cert: stamp-file GOLD 7BC4-4372-92A7-3897
/// @file
/// Whole files, replaced atomically and only when they change.
#pragma once

#include <array>
#include <cstdint>
#include <expected>
#include <span>

#include "core/quantity.hpp"
#include "storage/file_io.hpp"
#include "storage/file_types.hpp"
#include "storage/fs_limits.hpp"
#include "storage/fs_volume.hpp"

namespace storage {

/// What a user of the filesystem may do with its files.
// uses-cert: stamp GOLD 9559-5386-112F-36B7
class IFileStore {
public:
    /// Implementations are released through this interface.
    virtual ~IFileStore() = default;

    /// Makes the file hold data. A reset leaves the old file or the new one.
    [[nodiscard]] virtual std::expected<ReplaceOutcome, FsFileError> replace(
        const FileName& name, std::span<const std::uint8_t> data) = 0;

    /// Copies the whole file into out and returns its size.
    [[nodiscard]] virtual std::expected<core::Size<core::bytes>, FsFileError>
    read(const FileName& name, std::span<std::uint8_t> out) const = 0;

    /// Removes the file.
    [[nodiscard]] virtual std::expected<void, FsFileError> remove(
        const FileName& name) = 0;
};

/// The store over the raw files. Not safe between tasks: FsService is.
// uses-cert: stamp GOLD 6F91-6568-8BB3-9B39
class FileStore final : public IFileStore {
public:
    /// Uses the files and the volume, which must outlive the store.
    // uses-cert: stamp GOLD 8DFC-2CF1-54F9-B549
    FileStore(IFileIo& io, const IFsVolume& volume) noexcept
        : io_{io}, volume_{volume}
    {
    }

    [[nodiscard]] std::expected<ReplaceOutcome, FsFileError> replace(
        const FileName& name, std::span<const std::uint8_t> data) override;

    [[nodiscard]] std::expected<core::Size<core::bytes>, FsFileError> read(
        const FileName& name, std::span<std::uint8_t> out) const override;

    [[nodiscard]] std::expected<void, FsFileError> remove(
        const FileName& name) override;

private:
    /// Fails unless a volume is mounted and the store takes the size.
    [[nodiscard]] std::expected<void, FsFileError> requireAccepted(
        std::span<const std::uint8_t> data) const;

    /// Whether the stored file holds exactly data.
    [[nodiscard]] std::expected<bool, FsFileError> holds(
        const FileName& name, std::span<const std::uint8_t> data);

    /// Whether a file of the same size holds data, block by block.
    [[nodiscard]] std::expected<bool, FsFileError> holdsAll(
        const FileName& name, std::span<const std::uint8_t> data);

    /// Whether the file holds part from offset on.
    [[nodiscard]] std::expected<bool, FsFileError> holdsBlock(
        const FileName& name, core::Size<core::bytes> offset,
        std::span<const std::uint8_t> part);

    /// Size of a file of the mounted volume that must exist.
    [[nodiscard]] std::expected<core::Size<core::bytes>, FsFileError>
    storedSize(const FileName& name) const;

    /// Fails with Full unless twice the size and a slot are free.
    [[nodiscard]] std::expected<void, FsFileError> requireRoom(
        const FileName& name, std::span<const std::uint8_t> data) const;

    /// Fails with Full when a new name finds no slot.
    [[nodiscard]] std::expected<void, FsFileError> requireSlot(
        const FileName& name) const;

    IFileIo& io_;
    const IFsVolume& volume_;
    std::array<std::uint8_t, kCompareBytes> block_{};
};

}  // namespace storage
