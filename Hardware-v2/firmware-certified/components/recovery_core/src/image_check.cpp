// uses-cert: stamp-file GOLD 1F51-B573-48EC-3F46
/// @file
/// The checks of a downloaded recovery image.

#include "recovery/image_check.hpp"

#include <algorithm>
#include <cstdint>

#include "boot/safe_image_scanner.hpp"
#include "recovery/app_image.hpp"
#include "recovery/recovery_constants.hpp"

namespace recovery {

// uses-cert: stamp GOLD D654-1140-09E9-8FD0
std::expected<void, InstallRefusal> ImageCheck::check(
    const RecoveryEntry& entry, std::span<const std::byte> image,
    const ISha256& sha)
{
    const auto length = static_cast<std::size_t>(entry.size().value().value());
    if (image.size() != length) {
        return std::unexpected(InstallRefusal::BadSize);
    }
    if (sha.of(image) != entry.fileDigest()) {
        return std::unexpected(InstallRefusal::Digest);
    }
    return checkKind(image).and_then(
        [&] { return checkApproval(entry, image, sha); });
}

// uses-cert: stamp GOLD 5327-0F67-790E-E8D6
std::expected<void, InstallRefusal> ImageCheck::checkApproval(
    const RecoveryEntry& entry, std::span<const std::byte> image,
    const ISha256& sha)
{
    const auto appended = appendedDigestOf(image);
    if (!appended) {
        return std::unexpected(InstallRefusal::NoImageDigest);
    }
    if (sha.of(image.first(appended->covered)) != appended->stored) {
        return std::unexpected(InstallRefusal::Digest);
    }
    if (!entry.approves(appended->stored)) {
        return std::unexpected(InstallRefusal::NotListed);
    }
    return {};
}

// uses-cert: stamp GOLD 88DA-F2C6-5121-E63F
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

// uses-cert: stamp GOLD B8AA-4CD5-1911-E2D1
bool ImageCheck::isApplication(std::span<const std::byte> image) noexcept
{
    constexpr std::size_t end =
        kAppDescriptorOffset + kAppDescriptorMagic.size();
    return image.size() >= end && image.front() == kImageMagic &&
           std::ranges::equal(
               image.subspan(kAppDescriptorOffset, kAppDescriptorMagic.size()),
               kAppDescriptorMagic);
}

// uses-cert: stamp GOLD D188-14D0-4138-26A2
bool ImageCheck::isRecovery(std::span<const std::byte> image) noexcept
{
    boot::SafeImageScanner scanner;
    scanner.feed({reinterpret_cast<const std::uint8_t*>(image.data()),
                  image.size()});
    return scanner.found();
}

}  // namespace recovery
