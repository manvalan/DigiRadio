// uses-cert: stamp-file GOLD 7E4F-6FB6-752C-B914
/// @file
/// The recovery image a manifest offers, checked.
#pragma once

#include <expected>
#include <span>
#include <string_view>
#include <vector>

#include "core/bounded.hpp"
#include "core/ids.hpp"
#include "core/quantity.hpp"
#include "recovery/image_url.hpp"
#include "recovery/image_version.hpp"
#include "recovery/install_refusal.hpp"
#include "recovery/recovery_constants.hpp"

namespace recovery {

/// The length of an image that fits a slot.
using ImageSize = core::Bounded<core::Size<core::bytes>, ImageSizeRange>;

/// The members of the manifest entry, decoded from its format but not yet
/// checked. The views live as long as the call that reads them.
// uses-cert: stamp GOLD B031-6207-7482-589E
struct EntryFields {
    /// Name of the release, vX.Y.Z[-suffix].
    std::string_view version;
    /// Where the image is.
    std::string_view url;
    /// Bytes of the file.
    core::Size<core::bytes> size;
    /// SHA-256 of the file, in hexadecimal.
    std::string_view sha256;
    /// Digests appended to the images tried and approved, in hexadecimal.
    std::span<const std::string_view> approved;
};

/// The two kinds of digest of an entry, which are never the same thing.
// uses-cert: stamp GOLD 2DF3-3708-524B-20B2
struct EntryDigests {
    /// SHA-256 of the whole file.
    core::Sha256Digest file;
    /// The digests appended to the approved images.
    std::vector<core::Sha256Digest> approved;
};

/// A recovery image that may be downloaded: every object has a version, a
/// site address, a length that fits a slot and a list of approved images.
// uses-cert: stamp GOLD 1D82-6149-5C9A-135C
class RecoveryEntry {
public:
    /// The entry of the fields, or the first rule they break.
    [[nodiscard]] static std::expected<RecoveryEntry, InstallRefusal>
    fromFields(const EntryFields& fields);

    /// Name of the release.
    // uses-cert: stamp GOLD CDC0-B4D7-07D7-7481
    [[nodiscard]] const ImageVersion& version() const noexcept
    {
        return version_;
    }

    /// Where the image is.
    // uses-cert: stamp GOLD 446D-76FE-E744-486B
    [[nodiscard]] const ImageUrl& url() const noexcept { return url_; }

    /// Bytes of the file.
    // uses-cert: stamp GOLD B986-AC6E-783A-3A46
    [[nodiscard]] ImageSize size() const noexcept { return size_; }

    /// SHA-256 of the file.
    // uses-cert: stamp GOLD 26AF-0448-7AF3-1413
    [[nodiscard]] const core::Sha256Digest& fileDigest() const noexcept
    {
        return digests_.file;
    }

    /// True when an image with this appended digest may be installed.
    [[nodiscard]] bool approves(
        const core::Sha256Digest& appended) const noexcept;

private:
    /// Keeps fields already checked by fromFields().
    RecoveryEntry(ImageUrl url, ImageVersion version, ImageSize size,
                  EntryDigests digests);

    ImageUrl url_;
    ImageVersion version_;
    ImageSize size_;
    EntryDigests digests_;
};

}  // namespace recovery
