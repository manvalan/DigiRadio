// uses-cert: stamp-file GOLD 53F1-D88C-D3B5-1EEC
/// @file
/// Host tests of the validated recovery entry of the manifest.

#include <array>
#include <span>
#include <string_view>

#include <gtest/gtest.h>

#include "install_fixtures.hpp"
#include "recovery/recovery_entry.hpp"

namespace {

using namespace recovery_test;
using recovery::InstallRefusal;
using recovery::RecoveryEntry;

constexpr std::array<std::string_view, 2> kApproved = {kOtherDigestHex,
                                                       kDigestHex};

/// Fields of an entry that passes every rule.
// uses-cert: stamp GOLD B0BA-7D12-E921-6DD3
recovery::EntryFields goodFields()
{
    return {kVersion, kUrl, kImageBytes, kDigestHex, kApproved};
}

/// Why the fields give no entry.
// uses-cert: stamp GOLD D137-9D2F-777E-0A8C
InstallRefusal refusalOf(const recovery::EntryFields& fields)
{
    const auto entry = RecoveryEntry::fromFields(fields);
    EXPECT_FALSE(entry.has_value());
    return entry ? InstallRefusal::Flash : entry.error();
}

// uses-cert: stamp GOLD F050-F9E8-2179-8D9F
TEST(RecoveryEntry, KeepsTheCheckedFields)
{
    const auto entry = RecoveryEntry::fromFields(goodFields());

    ASSERT_TRUE(entry.has_value());
    EXPECT_EQ(entry->url().text(), kUrl);
    EXPECT_EQ(entry->size().value(), kImageBytes);
    EXPECT_EQ(entry->version().text(), kVersion);
    EXPECT_EQ(entry->fileDigest().bytes().front(), kFirstDigestByte);
    EXPECT_EQ(entry->fileDigest().bytes()[1], kSecondDigestByte);
}

// uses-cert: stamp GOLD B9CD-4201-24B3-4D78
TEST(RecoveryEntry, RefusesAnAddressOutsideTheReleaseFolder)
{
    for (const std::string_view url : kRefusedUrls) {
        auto fields = goodFields();
        fields.url = url;
        EXPECT_EQ(refusalOf(fields), InstallRefusal::BadUrl) << url;
    }
}

// uses-cert: stamp GOLD 417B-783D-33F0-4F05
TEST(RecoveryEntry, RefusesATextThatIsNoDigest)
{
    for (const std::string_view text : kRefusedDigests) {
        auto fields = goodFields();
        fields.sha256 = text;
        EXPECT_EQ(refusalOf(fields), InstallRefusal::BadDigest) << text;
    }
}

// uses-cert: stamp GOLD 4497-6D94-C1C2-5872
TEST(RecoveryEntry, AcceptsAnImageAsLargeAsTheSlot)
{
    auto fields = goodFields();
    fields.size = kSlotBytes;

    EXPECT_TRUE(RecoveryEntry::fromFields(fields).has_value());
}

// uses-cert: stamp GOLD 831A-525B-C452-7879
TEST(RecoveryEntry, RefusesAnEmptyImage)
{
    auto fields = goodFields();
    fields.size = kNoBytes;

    EXPECT_EQ(refusalOf(fields), InstallRefusal::BadSize);
}

// uses-cert: stamp GOLD A43E-5284-465C-3B12
TEST(RecoveryEntry, RefusesAnImageLargerThanTheSlot)
{
    auto fields = goodFields();
    fields.size = kTooManyBytes;

    EXPECT_EQ(refusalOf(fields), InstallRefusal::TooBig);
}

// uses-cert: stamp GOLD 660F-18E5-E154-664B
TEST(RecoveryEntry, ApprovesOnlyTheDigestsOfTheList)
{
    constexpr std::array<std::string_view, 1> listed = {kOtherDigestHex};
    auto fields = goodFields();
    fields.approved = listed;

    const auto entry = RecoveryEntry::fromFields(fields);

    ASSERT_TRUE(entry.has_value());
    EXPECT_TRUE(entry->approves(otherDigest()));
    EXPECT_FALSE(entry->approves(offeredDigest()));
    EXPECT_FALSE(entry->approves(entry->fileDigest()));
}

// uses-cert: stamp GOLD 2FE0-F9EB-A7EA-F95D
TEST(RecoveryEntry, RefusesAnApprovedTextThatIsNoDigest)
{
    constexpr std::array<std::string_view, 2> listed = {kDigestHex, kVersion};
    auto fields = goodFields();
    fields.approved = listed;

    EXPECT_EQ(refusalOf(fields), InstallRefusal::BadDigest);
}

// uses-cert: stamp GOLD 0CDB-AF52-7573-7079
TEST(RecoveryEntry, RefusesWithAnEmptyApprovedList)
{
    auto fields = goodFields();
    fields.approved = {};

    EXPECT_EQ(refusalOf(fields), InstallRefusal::NotListed);
}

// uses-cert: stamp GOLD C5C2-2051-2A4C-18A1
TEST(RecoveryEntry, AcceptsAReleaseOrSuffixedVersion)
{
    for (const std::string_view text : kAcceptedVersions) {
        auto fields = goodFields();
        fields.version = text;
        const auto entry = RecoveryEntry::fromFields(fields);
        ASSERT_TRUE(entry.has_value()) << text;
        EXPECT_EQ(entry->version().text(), text);
    }
}

// uses-cert: stamp GOLD 75B7-78FC-26C0-2663
TEST(RecoveryEntry, RefusesATextThatIsNoVersion)
{
    for (const std::string_view text : kRefusedVersions) {
        auto fields = goodFields();
        fields.version = text;
        EXPECT_EQ(refusalOf(fields), InstallRefusal::BadVersion) << text;
    }
}

}  // namespace
