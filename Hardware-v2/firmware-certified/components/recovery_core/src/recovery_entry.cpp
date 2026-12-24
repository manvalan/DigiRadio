// uses-cert: stamp-file GOLD AB6D-1585-F205-B153
/// @file
/// The rules of the recovery entry of a manifest.

#include "recovery/recovery_entry.hpp"

#include <algorithm>
#include <utility>

#include "recovery/digest_hex.hpp"

namespace recovery {

namespace {

/// The length as a checked size, or the side of the range it falls out of.
// uses-cert: stamp GOLD 4BEF-C3E2-1688-F4CA
std::expected<ImageSize, InstallRefusal> checkedSize(
    core::Size<core::bytes> bytes)
{
    const auto size = ImageSize::make(bytes);
    if (size) {
        return *size;
    }
    return std::unexpected(size.error() == core::RangeError::AboveMax
                               ? InstallRefusal::TooBig
                               : InstallRefusal::BadSize);
}

/// The digest of the entry, if it is one of the approved ones.
// uses-cert: stamp GOLD 6DA8-5421-E935-A9E4
std::expected<core::Sha256Digest, InstallRefusal> approvedDigest(
    const EntryFields& fields)
{
    const auto digest = digestFromHex(fields.sha256);
    if (!digest) {
        return std::unexpected(InstallRefusal::BadDigest);
    }
    const auto matches = [&digest](std::string_view text) {
        return digestFromHex(text) == digest;
    };
    if (!std::ranges::any_of(fields.approved, matches)) {
        return std::unexpected(InstallRefusal::NotListed);
    }
    return *digest;
}

}  // namespace

// uses-cert: stamp GOLD DDFB-B76A-E994-C873
std::expected<RecoveryEntry, InstallRefusal> RecoveryEntry::fromFields(
    const EntryFields& fields)
{
    auto url = ImageUrl::parse(fields.url);
    if (!url) {
        return std::unexpected(InstallRefusal::BadUrl);
    }
    const auto size = checkedSize(fields.size);
    if (!size) {
        return std::unexpected(size.error());
    }
    const auto digest = approvedDigest(fields);
    if (!digest) {
        return std::unexpected(digest.error());
    }
    return RecoveryEntry(std::move(*url), *size, *digest);
}

// uses-cert: stamp GOLD 27FB-6808-64B6-B30E
RecoveryEntry::RecoveryEntry(ImageUrl url, ImageSize size,
                             const core::Sha256Digest& digest)
    : url_(std::move(url)), size_(size), digest_(digest)
{
}

}  // namespace recovery
