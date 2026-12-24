// uses-cert: stamp-file GOLD AC83-F9FC-D57B-3B1F
/// @file
/// The manifest of a release, good and broken member by member.
#include <gtest/gtest.h>

#include <string>

#include "api/release_manifest.hpp"
#include "manifest_text.hpp"
#include "release_test_constants.hpp"

namespace {

using api::ManifestError;
using api_test::bodyOf;
using api_test::goodMembers;
using api_test::jsonText;
using api_test::Members;

/// A list of the given number of copies of one digest.
// uses-cert: stamp GOLD 54C4-3CE8-3F69-FE8F
std::string listOf(std::size_t count)
{
    std::string list = "[";
    for (std::size_t entry = 0; entry < count; ++entry) {
        list += (entry == 0 ? "" : ",") + jsonText(api_test::kDigestHex);
    }
    return list + "]";
}

/// The error of the good manifest with one member replaced.
// uses-cert: stamp GOLD 7EC0-5E53-152C-8B1C
std::optional<ManifestError> errorWith(const std::string& name,
                                       const std::string& value)
{
    Members members = goodMembers();
    members[name] = value;
    const std::string body = bodyOf(members);
    const auto manifest = api::parseReleaseManifest(body);
    if (manifest) {
        return std::nullopt;
    }
    return manifest.error();
}

// uses-cert: stamp GOLD 9ADD-8FED-1925-7A13
struct BadMember {
    const char* name;
    std::string value;
    ManifestError error;
};

}  // namespace

// uses-cert: stamp GOLD 7790-F53F-F6E5-22A6
TEST(ReleaseManifest, AGoodManifestGivesItsImage)
{
    const std::string body = bodyOf(goodMembers());

    const auto manifest = api::parseReleaseManifest(body);

    ASSERT_TRUE(manifest.has_value());
    const api::ReleaseImage& image = manifest->image;
    EXPECT_EQ(manifest->board, api::BoardModel::DigiRadioV2);
    EXPECT_EQ(image.project.text(), "digiradio_certified");
    EXPECT_EQ(image.version.text(), "1.2.0");
    EXPECT_EQ(image.file.size.value(), api_test::kImageSize);
    EXPECT_EQ(image.file.sha256.hex(), api_test::kDigestHex);
    EXPECT_EQ(image.file.url.text(), api_test::kImageUrl);
}

// uses-cert: stamp GOLD 8E5C-F0F1-C512-D69D
TEST(ReleaseManifest, AGoodManifestGivesItsNotesAndApprovals)
{
    const std::string body = bodyOf(goodMembers());

    const auto manifest = api::parseReleaseManifest(body);

    ASSERT_TRUE(manifest.has_value());
    EXPECT_EQ(manifest->notes, "Più stabile");
    ASSERT_EQ(manifest->approved.size(), 1U);
    EXPECT_EQ(manifest->approved.front().hex(), api_test::kOtherDigestHex);
}

// uses-cert: stamp GOLD D037-A42F-343C-07CF
TEST(ReleaseManifest, UnknownMembersAreIgnored)
{
    EXPECT_EQ(errorWith("minimum", jsonText("1.0.0")), std::nullopt);
}

/// The recovery image a later release announces beside its own image.
// uses-cert: stamp GOLD 4171-678C-ABE5-C667
TEST(ReleaseManifest, AnUnknownObjectWithAListIsIgnored)
{
    const std::string recovery = "{\"version\":" + jsonText("1.0.0") +
                                 ",\"url\":" + jsonText("x.bin") +
                                 ",\"size\":1,\"approved\":" +
                                 listOf(1) + "}";
    EXPECT_EQ(errorWith("recovery", recovery), std::nullopt);
}

// uses-cert: stamp GOLD B109-F8F6-AF41-2C58
TEST(ReleaseManifest, EveryMemberIsRequired)
{
    for (const auto& [name, value] : goodMembers()) {
        Members members = goodMembers();
        members.erase(name);
        const std::string body = bodyOf(members);

        const auto manifest = api::parseReleaseManifest(body);

        ASSERT_FALSE(manifest.has_value()) << name;
        EXPECT_EQ(manifest.error(), ManifestError::MissingField) << name;
    }
}

// uses-cert: stamp GOLD 17B2-AB34-28BA-534A
TEST(ReleaseManifest, AMemberOfAnotherTypeIsRefused)
{
    for (const auto& [name, value] : goodMembers()) {
        EXPECT_EQ(errorWith(name, "true"), ManifestError::WrongType) << name;
    }
    EXPECT_EQ(errorWith("size", "1.5"), ManifestError::WrongType);
    EXPECT_EQ(errorWith("approved", "[1]"), ManifestError::BadApproved);
}

// uses-cert: stamp GOLD 22B1-DD83-E925-68C4
TEST(ReleaseManifest, AWrongNameIsRefusedForItsReason)
{
    const std::string tooLong(api_test::kNameTooLong, '1');
    const BadMember rows[] = {
        {"schema", "2", ManifestError::BadSchema},
        {"board", jsonText("digiradio-v1"), ManifestError::BadBoard},
        {"project", jsonText(""), ManifestError::BadProject},
        {"version", jsonText(tooLong), ManifestError::BadVersion}};

    for (const BadMember& row : rows) {
        EXPECT_EQ(errorWith(row.name, row.value), row.error)
            << row.name << "=" << row.value;
    }
}

// uses-cert: stamp GOLD 0A14-DE0E-7BD5-322D
TEST(ReleaseManifest, AWrongSizeOrDigestIsRefusedForItsReason)
{
    const BadMember rows[] = {
        {"size", "0", ManifestError::BadSize},
        {"size", "-1", ManifestError::BadSize},
        {"size", "4194305", ManifestError::BadSize},
        {"sha256", jsonText("abcd"), ManifestError::BadDigest},
        {"sha256", jsonText(api_test::kUpperDigestHex),
         ManifestError::BadDigest},
        {"approved", "[" + jsonText("abcd") + "]", ManifestError::BadApproved}};

    for (const BadMember& row : rows) {
        EXPECT_EQ(errorWith(row.name, row.value), row.error)
            << row.name << "=" << row.value;
    }
}

// uses-cert: stamp GOLD 898E-72F2-189F-D118
TEST(ReleaseManifest, AnImageUrlElsewhereIsRefused)
{
    for (const char* url :
         {"http://digiradio.michelebigi.it/firmware/v2/a.bin",
          "https://example.org/firmware/v2/a.bin",
          "https://digiradio.michelebigi.it/a.bin"}) {
        EXPECT_EQ(errorWith("url", jsonText(url)), ManifestError::BadUrl)
            << url;
    }
}

// uses-cert: stamp GOLD FF35-0118-0D20-635F
TEST(ReleaseManifest, SixteenApprovalsFitAndMoreDoNot)
{
    EXPECT_EQ(errorWith("approved", listOf(api::kMaxApprovedImages)),
              std::nullopt);
    EXPECT_EQ(errorWith("approved", listOf(api_test::kOneApprovedTooMany)),
              ManifestError::BadApproved);
    EXPECT_TRUE(errorWith("approved", listOf(api_test::kFarTooManyApproved))
                    .has_value());
}

// uses-cert: stamp GOLD 1E2E-325E-C589-384B
TEST(ReleaseManifest, AManifestOverTheLimitIsNotRead)
{
    const std::string body = bodyOf(goodMembers());
    const std::size_t limit =
        static_cast<std::size_t>(api::kManifestMaxBytes.value());
    const std::string full = body + std::string(limit - body.size(), ' ');
    const std::string over = full + " ";

    EXPECT_TRUE(api::parseReleaseManifest(full).has_value());
    const auto refused = api::parseReleaseManifest(over);
    ASSERT_FALSE(refused.has_value());
    EXPECT_EQ(refused.error(), ManifestError::TooLarge);
}

// uses-cert: stamp GOLD 05E8-780A-0DF0-833B
TEST(ReleaseManifest, TextThatIsNotOneObjectIsRefused)
{
    for (const char* text : {"", "[]", "{", R"({"a":1,"a":2})", "{} x"}) {
        const auto manifest = api::parseReleaseManifest(text);

        ASSERT_FALSE(manifest.has_value()) << text;
        EXPECT_EQ(manifest.error(), ManifestError::InvalidJson) << text;
    }
}

// uses-cert: stamp GOLD 6E27-C822-E553-D405
TEST(ReleaseManifest, AManifestWithoutReleasedReleasesNothing)
{
    const std::string body = bodyOf(goodMembers());

    const auto manifest = api::parseReleaseManifest(body);

    ASSERT_TRUE(manifest.has_value());
    EXPECT_TRUE(manifest->released.empty());
}

// uses-cert: stamp GOLD 935F-0D1B-93DF-82D0
TEST(ReleaseManifest, AnApprovedDigestCanBeReleased)
{
    Members members = goodMembers();
    members["released"] = "[" + jsonText(api_test::kOtherDigestHex) + "]";
    const std::string body = bodyOf(members);

    const auto manifest = api::parseReleaseManifest(body);

    ASSERT_TRUE(manifest.has_value());
    ASSERT_EQ(manifest->released.size(), 1U);
    EXPECT_EQ(manifest->released.front(), manifest->approved.front());
}

// A digest released without being approved would confirm on a new radio
// and never on an older one, which reads only "approved".
// uses-cert: stamp GOLD 382F-E71A-6558-15B2
TEST(ReleaseManifest, AReleasedDigestMustBeApproved)
{
    EXPECT_EQ(errorWith("released",
                        "[" + jsonText(api_test::kDigestHex) + "]"),
              ManifestError::BadReleased);
}

// uses-cert: stamp GOLD 8054-2678-BCB0-74E1
TEST(ReleaseManifest, ABrokenReleasedIsRefused)
{
    EXPECT_EQ(errorWith("released", "true"), ManifestError::BadReleased);
    EXPECT_EQ(errorWith("released", "[1]"), ManifestError::BadReleased);
    EXPECT_EQ(errorWith("released", listOf(api_test::kOneApprovedTooMany)),
              ManifestError::BadReleased);
}

// The reference to Michele's yes is for people: the radio does not read it.
// uses-cert: stamp GOLD AD5B-A2CD-8F18-58E3
TEST(ReleaseManifest, TheReferenceToTheYesIsIgnored)
{
    Members members = goodMembers();
    members["released"] = "[" + jsonText(api_test::kOtherDigestHex) + "]";
    members["released_by"] = jsonText("Michele, 25/12");

    const auto manifest = api::parseReleaseManifest(bodyOf(members));

    ASSERT_TRUE(manifest.has_value());
    EXPECT_EQ(manifest->released.size(), 1U);
}
