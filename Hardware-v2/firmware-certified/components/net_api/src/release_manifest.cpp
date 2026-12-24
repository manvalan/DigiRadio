// uses-cert: stamp-file GOLD 7AE9-E449-8E86-B44B
/// @file
/// Reads the manifest of a release, member by member.

#include "api/release_manifest.hpp"

#include <optional>
#include <utility>

#include "api/json_keys.hpp"
#include "api/json_reader.hpp"
#include "api/recovery_member.hpp"

namespace api {

namespace {

template <typename Value>
using Parsed = std::expected<Value, ManifestError>;

/// The manifest reason of a failure of the JSON reader.
// uses-cert: stamp GOLD 7763-5030-56C5-A1B5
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
// uses-cert: stamp GOLD 939C-035E-B664-FED7
Parsed<Value> required(std::optional<Value> value, ManifestError wrong)
{
    if (!value) {
        return std::unexpected(wrong);
    }
    return std::move(*value);
}

/// A text member, built into its type by make.
template <typename Value>
// uses-cert: stamp GOLD 37BA-E7BB-04F2-CF90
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
// uses-cert: stamp GOLD 6ABF-C3BF-0D32-E99F
Parsed<std::int64_t> numberMember(const JsonObject& object,
                                  std::string_view name)
{
    return object.integer(name).transform_error(reasonOf);
}

/// Schema and board: whether this firmware reads the manifest at all.
// uses-cert: stamp GOLD 1644-4F1A-5451-C8F1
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
// uses-cert: stamp GOLD 1A58-38B8-5011-005B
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
// uses-cert: stamp GOLD 28EE-CF22-A1BC-3057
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
// uses-cert: stamp GOLD 7BD9-70B0-5D2D-311E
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
// uses-cert: stamp GOLD AAC8-FD1D-C0B6-3979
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
// uses-cert: stamp GOLD 595D-00E3-89FE-8A5F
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
// uses-cert: stamp GOLD 0E07-2742-8354-95FF
Parsed<std::vector<ImageDigest>> approvedOf(const JsonObject& object)
{
    const auto list = object.array(keys::kApproved);
    if (!list) {
        return std::unexpected(reasonOf(list.error()));
    }
    return digestsOf(*list);
}

/// Every member of the manifest, checked.
// uses-cert: stamp GOLD A4B3-D2C0-D462-4178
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
    return approvedOf(object).transform([&](auto approved) {
        return ReleaseManifest{*board, *image, *notes, std::move(approved),
                               recoveryMemberOf(object)};
    });
}

}  // namespace

// uses-cert: stamp GOLD 982E-EFC9-30D7-A325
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
