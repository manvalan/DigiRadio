// uses-cert: stamp-file GOLD EC7D-38A1-B77C-6196
/// @file
/// The image file on U3.
#include "radio_shell/u3_image_file.hpp"

#include "radio_shell/u3_image_constants.hpp"

namespace radio_shell {

namespace {

/// Why a file that answered this error cannot be used.
// uses-cert: stamp GOLD 2F76-BCB4-8883-8074
radio::FallbackReason reasonOf(storage::FsFileError error) noexcept
{
    if (error == storage::FsFileError::NotMounted) {
        return radio::FallbackReason::NotMounted;
    }
    if (error == storage::FsFileError::NotFound) {
        return radio::FallbackReason::FileMissing;
    }
    return radio::FallbackReason::ReadFailed;
}

}  // namespace

// uses-cert: stamp GOLD 62DC-EBCC-6732-6E8F
U3ImageFile::U3ImageFile(const storage::IFileReader& files)
    : files_(files), name_(storage::FileName::make(kU3ImageFileName))
{
}

// uses-cert: stamp GOLD 1AAB-1783-A061-113E
radio::RadioResult<std::size_t> U3ImageFile::read(
    radio::StoreOffset offset, std::span<std::uint8_t> out) const
{
    if (!name_.has_value()) {
        return std::unexpected(radio::RadioError::Bus);
    }
    const auto copied = files_.readAt(*name_, offset.fromOrigin(), out);
    if (!copied.has_value()) {
        return std::unexpected(radio::RadioError::Bus);
    }
    return static_cast<std::size_t>(copied->value());
}

// uses-cert: stamp GOLD C0D1-DC60-99BE-0DE0
std::optional<radio::FallbackReason> U3ImageFile::unavailability() const
{
    if (!name_.has_value()) {
        return reasonOf(name_.error());
    }
    const auto size = files_.size(*name_);
    if (!size.has_value()) {
        return reasonOf(size.error());
    }
    if (!size->has_value()) {
        return radio::FallbackReason::FileMissing;
    }
    return std::nullopt;
}

}  // namespace radio_shell
