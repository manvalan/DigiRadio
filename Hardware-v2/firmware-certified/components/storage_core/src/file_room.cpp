// uses-cert: stamp-file GOLD E540-B180-87F4-69C0
/// @file
/// The room check shared by the store and the stream writer.
#include "storage/file_room.hpp"

#include "storage/fs_limits.hpp"

namespace storage {
namespace {

/// Fails with Full when a new name finds no slot.
// uses-cert: stamp GOLD FDB6-ED38-54ED-61AC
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

// uses-cert: stamp GOLD FDA5-133E-A2FE-00EF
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
