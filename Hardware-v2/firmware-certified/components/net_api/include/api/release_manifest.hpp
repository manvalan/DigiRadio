// uses-cert: stamp-file GOLD C2C4-0610-5869-94C6
/// @file
/// The manifest of the release published on the project site.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "api/release_types.hpp"
#include "core/quantity.hpp"
#include "recovery/recovery_entry.hpp"

namespace api {

/// The file of a release: how long it is, its digest and where it is.
// uses-cert: stamp GOLD FFB4-2802-36D0-FD24
struct ImageFile {
    /// Bytes of the file.
    core::Size<core::bytes> size;
    /// SHA-256 of the file.
    ImageDigest sha256;
    /// Where the file is.
    SiteUrl url;
};

/// The image a manifest offers.
// uses-cert: stamp GOLD B1E7-EB73-E127-0EB9
struct ReleaseImage {
    /// Project the image was built from.
    ProjectName project;
    /// Its version.
    ImageVersion version;
    /// Its file.
    ImageFile file;
};

/// A manifest of schema 1 whose every member has been checked.
// uses-cert: stamp GOLD 94E6-1A32-8334-DA06
struct ReleaseManifest {
    /// Board the release is for.
    BoardModel board;
    /// The image offered.
    ReleaseImage image;
    /// Short text for the person.
    std::string notes;
    /// Images tried and approved, at most kMaxApprovedImages: each one
    /// confirms after the full hour of listening.
    std::vector<ImageDigest> approved;
    /// Approved images the owner has already tried himself, released to
    /// every radio: each one confirms after the short window. Empty when
    /// the manifest has no "released".
    std::vector<ImageDigest> released;
    /// The recovery image offered, when "recovery" is there and passes
    /// every rule of recovery::RecoveryEntry.
    std::optional<recovery::RecoveryEntry> recovery;
};

/// Why a text gives no manifest.
enum class ManifestError : std::uint8_t {
    /// Longer than kManifestMaxBytes, or nested or wide beyond the reader.
    TooLarge,
    /// Not one JSON object with different member names.
    InvalidJson,
    /// A member is absent.
    MissingField,
    /// A member has another JSON type.
    WrongType,
    /// Another schema.
    BadSchema,
    /// Another board.
    BadBoard,
    /// The project name breaks its rules.
    BadProject,
    /// The version breaks its rules.
    BadVersion,
    /// The size is not that of an image of a slot.
    BadSize,
    /// Not 64 lowercase hexadecimal digits.
    BadDigest,
    /// Not a file of the release folder of the site.
    BadUrl,
    /// Too many approved images, or one that is not a digest.
    BadApproved,
    /// "released" is not a list of approved digests.
    BadReleased
};

/// The manifest of the text, or why there is none. Unknown members are
/// ignored.
[[nodiscard]] std::expected<ReleaseManifest, ManifestError>
parseReleaseManifest(std::string_view text);

}  // namespace api
