// uses-cert: stamp-file GOLD EBB6-D1CD-14F9-106B
/// @file
/// Whether the volume has room for a file, the one rule for every writer.
#pragma once

#include <expected>

#include "core/quantity.hpp"
#include "storage/file_io.hpp"
#include "storage/file_types.hpp"
#include "storage/fs_volume.hpp"

namespace storage {

/// The volume and the files that a room check reads.
// uses-cert: stamp GOLD E112-B19C-7225-77E8
struct RoomSources {
    /// The files, for the slot of a new name.
    const IFileIo& io;
    /// The volume, for its free bytes.
    const IFsVolume& volume;
};

/// Passes when the volume has twice size free, so the temporary file and
/// the old one fit together, and a slot for a new name. Otherwise Full;
/// NotMounted without a volume, Io when the files cannot be counted.
[[nodiscard]] std::expected<void, FsFileError> requireRoom(
    const RoomSources& sources, const FileName& name,
    core::Size<core::bytes> size);

}  // namespace storage
