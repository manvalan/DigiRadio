// uses-cert: stamp-file GOLD D8F6-A133-905F-1EB1
/// @file
/// The recovery image a manifest offers, checked.
#pragma once

#include <expected>
#include <span>
#include <string_view>

#include "core/bounded.hpp"
#include "core/ids.hpp"
#include "core/quantity.hpp"
#include "recovery/image_url.hpp"
#include "recovery/install_refusal.hpp"
#include "recovery/recovery_constants.hpp"

namespace recovery {

/// The length of an image that fits a slot.
using ImageSize = core::Bounded<core::Size<core::bytes>, ImageSizeRange>;

/// The members of the manifest entry, decoded from its format but not yet
/// checked. The views live as long as the call that reads them.
// uses-cert: stamp GOLD 8A92-90F6-EA4E-8CCB
struct EntryFields {
    /// Where the image is.
    std::string_view url;
    /// Bytes of the file.
    core::Size<core::bytes> size;
    /// SHA-256 of the file, in hexadecimal.
    std::string_view sha256;
    /// Digests of the images tried and approved, in hexadecimal.
    std::span<const std::string_view> approved;
};

/// A recovery image that may be downloaded: every object has a site address,
/// a length that fits a slot and a digest of the approved list.
// uses-cert: stamp GOLD 4359-95A6-1C57-D875
class RecoveryEntry {
public:
    /// The entry of the fields, or the first rule they break.
    [[nodiscard]] static std::expected<RecoveryEntry, InstallRefusal>
    fromFields(const EntryFields& fields);

    /// Where the image is.
    // uses-cert: stamp GOLD 3FB4-B617-78EB-875E
    [[nodiscard]] const ImageUrl& url() const noexcept { return url_; }

    /// Bytes of the file.
    // uses-cert: stamp GOLD 99CB-F6E4-F736-6B1B
    [[nodiscard]] ImageSize size() const noexcept { return size_; }

    /// SHA-256 of the file.
    // uses-cert: stamp GOLD 5971-08F8-CAAF-A79E
    [[nodiscard]] const core::Sha256Digest& digest() const noexcept
    {
        return digest_;
    }

private:
    /// Keeps fields already checked by fromFields().
    RecoveryEntry(ImageUrl url, ImageSize size,
                  const core::Sha256Digest& digest);

    ImageUrl url_;
    ImageSize size_;
    core::Sha256Digest digest_;
};

}  // namespace recovery
