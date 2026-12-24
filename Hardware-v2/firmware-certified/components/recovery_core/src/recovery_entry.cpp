// uses-cert: stamp-file GOLD 5B05-5DFC-F8CC-1DF6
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

/// The approved list as digests; an empty list approves nothing.
// uses-cert: stamp GOLD 2104-D35C-280E-100A
std::expected<std::vector<core::Sha256Digest>, InstallRefusal> listedDigests(
    std::span<const std::string_view> texts)
{
    if (texts.empty()) {
        return std::unexpected(InstallRefusal::NotListed);
    }
    std::vector<core::Sha256Digest> listed;
    for (const std::string_view text : texts) {
        const auto digest = digestFromHex(text);
        if (!digest) {
            return std::unexpected(InstallRefusal::BadDigest);
        }
        listed.push_back(*digest);
    }
    return listed;
}

/// Both kinds of digest of the fields.
// uses-cert: stamp GOLD 3602-C9B4-5D95-EE88
std::expected<EntryDigests, InstallRefusal> checkedDigests(
    const EntryFields& fields)
{
    const auto file = digestFromHex(fields.sha256);
    if (!file) {
        return std::unexpected(InstallRefusal::BadDigest);
    }
    return listedDigests(fields.approved).transform([&file](auto approved) {
        return EntryDigests{*file, std::move(approved)};
    });
}

/// The two names of an image: what it is called and where it is.
// uses-cert: stamp GOLD E6B7-173B-1E40-FE62
struct EntryNames {
    ImageUrl url;
    ImageVersion version;
};

/// The names of the fields, or the first that breaks its rule.
// uses-cert: stamp GOLD 62AC-9632-E214-9721
std::expected<EntryNames, InstallRefusal> checkedNames(
    const EntryFields& fields)
{
    auto url = ImageUrl::parse(fields.url);
    if (!url) {
        return std::unexpected(InstallRefusal::BadUrl);
    }
    auto version = ImageVersion::parse(fields.version);
    if (!version) {
        return std::unexpected(InstallRefusal::BadVersion);
    }
    return EntryNames{std::move(*url), std::move(*version)};
}

}  // namespace

// uses-cert: stamp GOLD 7DB3-4705-FDD2-88B7
std::expected<RecoveryEntry, InstallRefusal> RecoveryEntry::fromFields(
    const EntryFields& fields)
{
    auto names = checkedNames(fields);
    if (!names) {
        return std::unexpected(names.error());
    }
    const auto size = checkedSize(fields.size);
    if (!size) {
        return std::unexpected(size.error());
    }
    auto digests = checkedDigests(fields);
    if (!digests) {
        return std::unexpected(digests.error());
    }
    return RecoveryEntry(std::move(names->url), std::move(names->version),
                         *size, std::move(*digests));
}

// uses-cert: stamp GOLD A74A-7729-E7AD-65A7
RecoveryEntry::RecoveryEntry(ImageUrl url, ImageVersion version,
                             ImageSize size, EntryDigests digests)
    : url_(std::move(url)),
      version_(std::move(version)),
      size_(size),
      digests_(std::move(digests))
{
}

// uses-cert: stamp GOLD 054F-A876-F9E1-BEB7
bool RecoveryEntry::approves(
    const core::Sha256Digest& appended) const noexcept
{
    return std::ranges::find(digests_.approved, appended) !=
           digests_.approved.end();
}

}  // namespace recovery
