// uses-cert: stamp-file GOLD EFAA-626E-9618-0E9A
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
// uses-cert: stamp GOLD 2575-70A5-9B06-7D02
std::string listOf(std::size_t count)
{
    std::string list = "[";
    for (std::size_t entry = 0; entry < count; ++entry) {
        list += (entry == 0 ? "" : ",") + jsonText(api_test::kDigestHex);
    }
    return list + "]";
}

/// The error of the good manifest with one member replaced.
// uses-cert: stamp GOLD F2D2-769E-3F0B-D286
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

// uses-cert: stamp GOLD CC70-BD43-D127-D211
struct BadMember {
    const char* name;
    std::string value;
    ManifestError error;
};

}  // namespace

// uses-cert: stamp GOLD 4ABE-936B-107E-5F8D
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

// uses-cert: stamp GOLD B4A9-FE97-9DFA-A6E4
TEST(ReleaseManifest, AGoodManifestGivesItsNotesAndApprovals)
{
    const std::string body = bodyOf(goodMembers());

    const auto manifest = api::parseReleaseManifest(body);

    ASSERT_TRUE(manifest.has_value());
    EXPECT_EQ(manifest->notes, "Più stabile");
    ASSERT_EQ(manifest->approved.size(), 1U);
    EXPECT_EQ(manifest->approved.front().hex(), api_test::kOtherDigestHex);
}

// uses-cert: stamp GOLD B73E-2BF0-A5CA-0BA8
TEST(ReleaseManifest, UnknownMembersAreIgnored)
{
    EXPECT_EQ(errorWith("minimum", jsonText("1.0.0")), std::nullopt);
}

/// The recovery image a later release announces beside its own image.
// uses-cert: stamp GOLD 5AA4-6A7A-51FB-8B9E
TEST(ReleaseManifest, AnUnknownObjectWithAListIsIgnored)
{
    const std::string recovery = "{\"version\":" + jsonText("1.0.0") +
                                 ",\"url\":" + jsonText("x.bin") +
                                 ",\"size\":1,\"approved\":" +
                                 listOf(1) + "}";
    EXPECT_EQ(errorWith("recovery", recovery), std::nullopt);
}

// uses-cert: stamp GOLD A74C-AFED-BA02-11AE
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

// uses-cert: stamp GOLD F26E-39C2-DC0D-60FB
TEST(ReleaseManifest, AMemberOfAnotherTypeIsRefused)
{
    for (const auto& [name, value] : goodMembers()) {
        EXPECT_EQ(errorWith(name, "true"), ManifestError::WrongType) << name;
    }
    EXPECT_EQ(errorWith("size", "1.5"), ManifestError::WrongType);
    EXPECT_EQ(errorWith("approved", "[1]"), ManifestError::BadApproved);
}

// uses-cert: stamp GOLD DB22-A275-8C78-F605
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

// uses-cert: stamp GOLD 546D-3BEC-6A3F-9275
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

// uses-cert: stamp GOLD DE3A-CFB7-4DDC-D5A2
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

// uses-cert: stamp GOLD 0A98-20C5-C868-60A8
TEST(ReleaseManifest, SixteenApprovalsFitAndMoreDoNot)
{
    EXPECT_EQ(errorWith("approved", listOf(api::kMaxApprovedImages)),
              std::nullopt);
    EXPECT_EQ(errorWith("approved", listOf(api_test::kOneApprovedTooMany)),
              ManifestError::BadApproved);
    EXPECT_TRUE(errorWith("approved", listOf(api_test::kFarTooManyApproved))
                    .has_value());
}

// uses-cert: stamp GOLD 7492-57AB-A4C0-D407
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

// uses-cert: stamp GOLD D354-0DBB-2DB0-3080
TEST(ReleaseManifest, TextThatIsNotOneObjectIsRefused)
{
    for (const char* text : {"", "[]", "{", R"({"a":1,"a":2})", "{} x"}) {
        const auto manifest = api::parseReleaseManifest(text);

        ASSERT_FALSE(manifest.has_value()) << text;
        EXPECT_EQ(manifest.error(), ManifestError::InvalidJson) << text;
    }
}

// uses-cert: stamp GOLD 1137-173C-8257-9873
TEST(ReleaseManifest, AManifestWithoutReleasedReleasesNothing)
{
    const std::string body = bodyOf(goodMembers());

    const auto manifest = api::parseReleaseManifest(body);

    ASSERT_TRUE(manifest.has_value());
    EXPECT_TRUE(manifest->released.empty());
}

// uses-cert: stamp GOLD C966-5959-EC44-B6C3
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
// uses-cert: stamp GOLD 096B-BF98-DBB7-9256
TEST(ReleaseManifest, AReleasedDigestMustBeApproved)
{
    EXPECT_EQ(errorWith("released",
                        "[" + jsonText(api_test::kDigestHex) + "]"),
              ManifestError::BadReleased);
}

// uses-cert: stamp GOLD 193E-94AE-1FC6-2B10
TEST(ReleaseManifest, ABrokenReleasedIsRefused)
{
    EXPECT_EQ(errorWith("released", "true"), ManifestError::BadReleased);
    EXPECT_EQ(errorWith("released", "[1]"), ManifestError::BadReleased);
    EXPECT_EQ(errorWith("released", listOf(api_test::kOneApprovedTooMany)),
              ManifestError::BadReleased);
}

// The reference to Michele's yes is for people: the radio does not read it.
// uses-cert: stamp GOLD D657-427B-9A1E-A349
TEST(ReleaseManifest, TheReferenceToTheYesIsIgnored)
{
    Members members = goodMembers();
    members["released"] = "[" + jsonText(api_test::kOtherDigestHex) + "]";
    members["released_by"] = jsonText("Michele, 25/12");

    const auto manifest = api::parseReleaseManifest(bodyOf(members));

    ASSERT_TRUE(manifest.has_value());
    EXPECT_EQ(manifest->released.size(), 1U);
}
