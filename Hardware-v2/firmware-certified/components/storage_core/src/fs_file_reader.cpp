// uses-cert: stamp-file GOLD 7715-772E-2659-83C7
/// @file
/// Block reads of the files, refused while the volume is out of reach.
#include "storage/fs_file_reader.hpp"

namespace storage {

std::expected<std::optional<core::Size<core::bytes>>, FsFileError>
// uses-cert: stamp GOLD 7AF6-503D-66C7-7859
FsFileReader::size(const FileName& name) const
{
    const auto hold = access_.hold();
    if (!access_.mounted()) {
        return std::unexpected{FsFileError::NotMounted};
    }
    return access_.noted(io_.size(name));
}

// uses-cert: stamp GOLD DCD3-C49C-7E3B-2600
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
