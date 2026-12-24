// uses-cert: stamp-file GOLD 9B30-A61D-B62C-AB2A
/// @file
/// The checks of a downloaded recovery image.

#include "recovery/image_check.hpp"

#include <algorithm>
#include <cstdint>

#include "boot/safe_image_scanner.hpp"
#include "recovery/recovery_constants.hpp"

namespace recovery {

// uses-cert: stamp GOLD 285F-F2C7-AA3E-4ABA
std::expected<void, InstallRefusal> ImageCheck::check(
    const RecoveryEntry& entry, std::span<const std::byte> image,
    const ISha256& sha)
{
    const auto length = static_cast<std::size_t>(entry.size().value().value());
    if (image.size() != length) {
        return std::unexpected(InstallRefusal::BadSize);
    }
    if (sha.of(image) != entry.digest()) {
        return std::unexpected(InstallRefusal::Digest);
    }
    if (!isApplication(image)) {
        return std::unexpected(InstallRefusal::NotApp);
    }
    if (!isRecovery(image)) {
        return std::unexpected(InstallRefusal::NotSafe);
    }
    return {};
}

// uses-cert: stamp GOLD 328D-EDEA-3240-A169
bool ImageCheck::isApplication(std::span<const std::byte> image) noexcept
{
    constexpr std::size_t end =
        kAppDescriptorOffset + kAppDescriptorMagic.size();
    return image.size() >= end && image.front() == kImageMagic &&
           std::ranges::equal(
               image.subspan(kAppDescriptorOffset, kAppDescriptorMagic.size()),
               kAppDescriptorMagic);
}

// uses-cert: stamp GOLD D1C8-825A-021D-82EA
bool ImageCheck::isRecovery(std::span<const std::byte> image) noexcept
{
    boot::SafeImageScanner scanner;
    scanner.feed({reinterpret_cast<const std::uint8_t*>(image.data()),
                  image.size()});
    return scanner.found();
}

}  // namespace recovery
