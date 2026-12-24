// uses-cert: stamp-file GOLD CE93-B812-6714-F737
/// @file
/// The room check shared by the store and the stream writer.
#include "storage/file_room.hpp"

#include "storage/fs_limits.hpp"

namespace storage {
namespace {

/// Fails with Full when a new name finds no slot.
// uses-cert: stamp GOLD 220B-44A7-A3BC-AB82
std::expected<void, FsFileError> requireSlot(const IFileIo& io,
                                             const FileName& name)
{
    const auto present = io.size(name);
    const auto count = io.fileCount();
    if (!present || !count) {
        return std::unexpected{FsFileError::Io};
    }
    if (!*present && count->value() >= kMaxFiles) {
        return std::unexpected{FsFileError::Full};
    }
    return {};
}

}  // namespace

// uses-cert: stamp GOLD C142-1804-42E4-BDCE
std::expected<void, FsFileError> requireRoom(const RoomSources& sources,
                                             const FileName& name,
                                             core::Size<core::bytes> size)
{
    const auto usage = sources.volume.usage();
    if (!usage) {
        return std::unexpected{FsFileError::NotMounted};
    }
    if (usage->free() < size + size) {
        return std::unexpected{FsFileError::Full};
    }
    return requireSlot(sources.io, name);
}

}  // namespace storage
