// uses-cert: stamp-file GOLD 24E6-832A-1103-ECF1
/// @file
/// Block reads of the files, refused while the volume is out of reach.
#include "storage/fs_file_reader.hpp"

namespace storage {

std::expected<std::optional<core::Size<core::bytes>>, FsFileError>
// uses-cert: stamp GOLD 949F-EE7C-3E80-EBEA
FsFileReader::size(const FileName& name) const
{
    const auto hold = access_.hold();
    if (!access_.mounted()) {
        return std::unexpected{FsFileError::NotMounted};
    }
    return access_.noted(io_.size(name));
}

// uses-cert: stamp GOLD 023F-9C28-6157-F02F
std::expected<core::Size<core::bytes>, FsFileError> FsFileReader::readAt(
    const FileName& name, core::Size<core::bytes> offset,
    std::span<std::uint8_t> out) const
{
    const auto hold = access_.hold();
    if (!access_.mounted()) {
        return std::unexpected{FsFileError::NotMounted};
    }
    return access_.noted(io_.readAt(name, offset, out));
}

}  // namespace storage
