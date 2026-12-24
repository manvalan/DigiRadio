// uses-cert: stamp-file GOLD 533A-CDDC-47D2-0368
/// @file
/// Reads the manifest of a release, member by member.

#include "api/release_manifest.hpp"

#include <algorithm>
#include <optional>
#include <utility>

#include "api/json_keys.hpp"
#include "api/json_reader.hpp"

namespace api {

namespace {

template <typename Value>
using Parsed = std::expected<Value, ManifestError>;

/// The manifest reason of a failure of the JSON reader.
// uses-cert: stamp GOLD C789-63BB-C4A9-8523
ManifestError reasonOf(ApiError error)
{
    switch (error) {
    case ApiError::InvalidJson:
        return ManifestError::InvalidJson;
    case ApiError::MissingField:
        return ManifestError::MissingField;
    case ApiError::TooLarge:
        return ManifestError::TooLarge;
    default:
        return ManifestError::WrongType;
    }
}

/// The value, or the reason given when there is none.
template <typename Value>
// uses-cert: stamp GOLD C842-BB28-D80F-DBC0
Parsed<Value> required(std::optional<Value> value, ManifestError wrong)
{
    if (!value) {
        return std::unexpected(wrong);
    }
    return std::move(*value);
}

/// A text member, built into its type by make.
template <typename Value>
// uses-cert: stamp GOLD E231-9C6B-85B9-266A
Parsed<Value> member(const JsonObject& object, std::string_view name,
                     std::optional<Value> (*make)(std::string_view),
                     ManifestError wrong)
{
    const auto text = object.text(name);
    if (!text) {
        return std::unexpected(reasonOf(text.error()));
    }
    return required(make(*text), wrong);
}

/// A whole number member.
// uses-cert: stamp GOLD 1886-704B-3A47-E21A
Parsed<std::int64_t> numberMember(const JsonObject& object,
                                  std::string_view name)
{
    return object.integer(name).transform_error(reasonOf);
}

/// Schema and board: whether this firmware reads the manifest at all.
// uses-cert: stamp GOLD 1052-FC0A-7FDA-0D55
Parsed<BoardModel> boardOfManifest(const JsonObject& object)
{
    const auto schema = numberMember(object, keys::kSchema);
    if (!schema) {
        return std::unexpected(schema.error());
    }
    if (*schema != kReleaseSchema) {
        return std::unexpected(ManifestError::BadSchema);
    }
    return member(object, keys::kBoard, &boardOfName,
                  ManifestError::BadBoard);
}

/// The size of an image that fits an application slot.
// uses-cert: stamp GOLD D00D-05FE-2359-687E
Parsed<core::Size<core::bytes>> sizeOf(const JsonObject& object)
{
    const auto count = numberMember(object, keys::kSize);
    if (!count) {
        return std::unexpected(count.error());
    }
    const core::Size<core::bytes> size{*count};
    if (*count <= 0 || size > kMaxImageBytes) {
        return std::unexpected(ManifestError::BadSize);
    }
    return size;
}

/// Size, digest and place of the file.
// uses-cert: stamp GOLD 50DC-17F7-79AB-1E53
Parsed<ImageFile> fileOf(const JsonObject& object)
{
    const auto size = sizeOf(object);
    if (!size) {
        return std::unexpected(size.error());
    }
    const auto digest = member(object, keys::kSha256, &ImageDigest::fromHex,
                               ManifestError::BadDigest);
    if (!digest) {
        return std::unexpected(digest.error());
    }
    const auto url = member(object, keys::kUrl, &SiteUrl::ofRelease,
                            ManifestError::BadUrl);
    if (!url) {
        return std::unexpected(url.error());
    }
    return ImageFile{*size, *digest, *url};
}

/// Project, version and file of the image.
// uses-cert: stamp GOLD 7E66-2896-D1D8-FD45
Parsed<ReleaseImage> imageOf(const JsonObject& object)
{
    const auto project = member(object, keys::kProject, &ProjectName::make,
                                ManifestError::BadProject);
    if (!project) {
        return std::unexpected(project.error());
    }
    const auto version = member(object, keys::kVersion, &ImageVersion::make,
                                ManifestError::BadVersion);
    if (!version) {
        return std::unexpected(version.error());
    }
    const auto file = fileOf(object);
    if (!file) {
        return std::unexpected(file.error());
    }
    return ReleaseImage{*project, *version, *file};
}

/// One entry of the list of approved images.
// uses-cert: stamp GOLD 9EBE-525D-534F-74AE
std::optional<ImageDigest> approvalAt(const JsonArray& list,
                                      std::size_t index)
{
    const auto text = list.text(index);
    if (!text) {
        return std::nullopt;
    }
    return ImageDigest::fromHex(*text);
}

/// The digests of the list, at most kMaxApprovedImages.
// uses-cert: stamp GOLD 26A2-4715-FAB0-0A9C
Parsed<std::vector<ImageDigest>> digestsOf(const JsonArray& list)
{
    if (list.size() > kMaxApprovedImages) {
        return std::unexpected(ManifestError::BadApproved);
    }
    std::vector<ImageDigest> digests;
    for (std::size_t index = 0; index < list.size(); ++index) {
        const auto digest = approvalAt(list, index);
        if (!digest) {
            return std::unexpected(ManifestError::BadApproved);
        }
        digests.push_back(*digest);
    }
    return digests;
}

/// The approved images.
// uses-cert: stamp GOLD 6EE7-29E1-F83F-E04A
Parsed<std::vector<ImageDigest>> approvedOf(const JsonObject& object)
{
    const auto list = object.array(keys::kApproved);
    if (!list) {
        return std::unexpected(reasonOf(list.error()));
    }
    return digestsOf(*list);
}

/// Whether every released digest is also approved.
// uses-cert: stamp GOLD 0E0B-828A-889F-75BC
bool allApproved(const std::vector<ImageDigest>& released,
                 const std::vector<ImageDigest>& approved)
{
    return std::ranges::all_of(released, [&](const ImageDigest& digest) {
        return std::ranges::find(approved, digest) != approved.end();
    });
}

/// The released images: none without the member, which radios before it
/// do not read either.
// uses-cert: stamp GOLD 9169-3BAD-3059-DB5B
Parsed<std::vector<ImageDigest>> releasedOf(
    const JsonObject& object, const std::vector<ImageDigest>& approved)
{
    const auto list = object.array(keys::kReleased);
    if (!list) {
        if (list.error() == ApiError::MissingField) {
            return std::vector<ImageDigest>{};
        }
        return std::unexpected(ManifestError::BadReleased);
    }
    const auto digests = digestsOf(*list);
    if (!digests || !allApproved(*digests, approved)) {
        return std::unexpected(ManifestError::BadReleased);
    }
    return *digests;
}

/// Both lists of digests.
// uses-cert: stamp GOLD 827F-3D79-D090-0C0A
struct DigestLists {
    /// The approved images.
    std::vector<ImageDigest> approved;
    /// The released ones among them.
    std::vector<ImageDigest> released;
};

/// The approved images, then the released ones among them.
// uses-cert: stamp GOLD 57CA-693D-4DE0-D055
Parsed<DigestLists> listsOf(const JsonObject& object)
{
    auto approved = approvedOf(object);
    if (!approved) {
        return std::unexpected(approved.error());
    }
    auto released = releasedOf(object, *approved);
    if (!released) {
        return std::unexpected(released.error());
    }
    return DigestLists{std::move(*approved), std::move(*released)};
}

/// Every member of the manifest, checked.
// uses-cert: stamp GOLD 536D-06E5-8E41-AF43
Parsed<ReleaseManifest> manifestOf(const JsonObject& object)
{
    const auto board = boardOfManifest(object);
    if (!board) {
        return std::unexpected(board.error());
    }
    const auto image = imageOf(object);
    if (!image) {
        return std::unexpected(image.error());
    }
    const auto notes = object.text(keys::kNotes);
    if (!notes) {
        return std::unexpected(reasonOf(notes.error()));
    }
    return listsOf(object).transform([&](DigestLists lists) {
        return ReleaseManifest{*board, *image, *notes,
                               std::move(lists.approved),
                               std::move(lists.released)};
    });
}

}  // namespace

// uses-cert: stamp GOLD 07DF-B9D2-4853-A899
std::expected<ReleaseManifest, ManifestError> parseReleaseManifest(
    std::string_view text)
{
    const auto object = JsonReader::parse(text, kManifestMaxBytes);
    if (!object) {
        return std::unexpected(reasonOf(object.error()));
    }
    return manifestOf(*object);
}

}  // namespace api
