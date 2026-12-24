// uses-cert: stamp-file GOLD CDE8-20E3-8544-E42E
/// @file
/// The checks of a downloaded recovery image.

#include "recovery/image_check.hpp"

#include <algorithm>
#include <cstdint>

#include "boot/safe_image_scanner.hpp"
#include "recovery/recovery_constants.hpp"

namespace recovery {

// uses-cert: stamp GOLD F04C-154E-23D1-AD33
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
    return checkKind(image);
}

// uses-cert: stamp GOLD C82A-7A8E-B7A0-8766
std::expected<void, InstallRefusal> ImageCheck::checkKind(
    std::span<const std::byte> image) noexcept
{
    if (!isApplication(image)) {
        return std::unexpected(InstallRefusal::NotApp);
    }
    if (!isRecovery(image)) {
        return std::unexpected(InstallRefusal::NotSafe);
    }
    return {};
}

// uses-cert: stamp GOLD B687-9127-21DE-BE15
bool ImageCheck::isApplication(std::span<const std::byte> image) noexcept
{
    constexpr std::size_t end =
        kAppDescriptorOffset + kAppDescriptorMagic.size();
    return image.size() >= end && image.front() == kImageMagic &&
           std::ranges::equal(
               image.subspan(kAppDescriptorOffset, kAppDescriptorMagic.size()),
               kAppDescriptorMagic);
}

// uses-cert: stamp GOLD 8ABE-4C11-71E2-BABF
bool ImageCheck::isRecovery(std::span<const std::byte> image) noexcept
{
    boot::SafeImageScanner scanner;
    scanner.feed({reinterpret_cast<const std::uint8_t*>(image.data()),
                  image.size()});
    return scanner.found();
}

}  // namespace recovery
