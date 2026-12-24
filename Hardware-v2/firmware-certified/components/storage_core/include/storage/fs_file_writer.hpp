// uses-cert: stamp-file GOLD 768A-2EA9-0ADC-DA08
/// @file
/// IFileWriter of the mounted volume: a stream into a temporary file that
/// becomes the named file only once it reads back with the same CRC-32.
#pragma once

#include <array>
#include <cstdint>
#include <optional>

#include "storage/crc32.hpp"
#include "storage/file_room.hpp"
#include "storage/file_writer.hpp"
#include "storage/fs_access.hpp"
#include "storage/fs_limits.hpp"
#include "storage/ota_state.hpp"
#include "storage/temp_file.hpp"

namespace storage {

/// The file being written.
// uses-cert: stamp GOLD 849D-7433-EE08-1F3B
struct PendingFile {
    /// The name it will take.
    FileName name;
    /// The bytes announced by begin.
    core::Size<core::bytes> total;
    /// The bytes appended so far.
    core::Size<core::bytes> written;
    /// CRC-32 of the bytes appended so far.
    Crc32 crc;
};

/// Writes one file at a time under the lock of the volume. A format, an
/// update or any failure drops the temporary file, so the old file stays.
// uses-cert: stamp GOLD 86E3-7178-161F-2D9F
class FsFileWriter final : public IFileWriter {
public:
    /// What the writer works with. All must outlive it.
    // uses-cert: stamp GOLD F57B-D5C6-72B7-4A1A
    struct Parts {
        /// The lock and the state of the volume.
        const FsAccess& access;
        /// The temporary file.
        ITempFile& temp;
        /// The firmware update.
        const IOtaState& ota;
        /// The volume and the files, for the room.
        RoomSources room;
    };

    /// Takes the parts without touching them.
    // uses-cert: stamp GOLD 6BE9-6ADC-F223-C3DC
    explicit FsFileWriter(const Parts& parts) noexcept : parts_{parts} {}

    [[nodiscard]] std::expected<void, FsFileError> begin(
        const FileName& name, core::Size<core::bytes> total) override;

    [[nodiscard]] std::expected<void, FsFileError> append(
        std::span<const std::uint8_t> data) override;

    [[nodiscard]] std::expected<void, FsFileError> commit() override;

    void abort() noexcept override;

private:
    /// Why the volume may not be written now: a format or no volume, or
    /// an update.
    [[nodiscard]] std::optional<FsFileError> blocked() const;

    /// Why data may not be appended now; the file is open.
    [[nodiscard]] std::optional<FsFileError> appendRefusal(
        std::span<const std::uint8_t> data) const;

    /// Syncs the file and reads it back against the running CRC-32.
    [[nodiscard]] std::expected<void, FsFileError> verified();

    /// CRC-32 of the synced temporary file, read back block by block.
    [[nodiscard]] std::expected<std::uint32_t, FsFileError> readBackCrc();

    /// Drops the temporary file and returns the failure.
    std::unexpected<FsFileError> dropped(FsFileError why) noexcept;

    /// Publishes the room of the volume after a commit.
    void publishUsage() const;

    Parts parts_;
    std::optional<PendingFile> pending_;
    std::array<std::uint8_t, kCompareBytes> block_{};
};

}  // namespace storage
