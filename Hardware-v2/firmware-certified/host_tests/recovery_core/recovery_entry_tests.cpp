// uses-cert: stamp-file GOLD 2123-8C1D-E5D4-6802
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
// uses-cert: stamp GOLD 80B7-5157-641C-F942
recovery::EntryFields goodFields()
{
    return {kVersion, kUrl, kImageBytes, kDigestHex, kApproved};
}

/// Why the fields give no entry.
// uses-cert: stamp GOLD 4105-0CFE-2828-A716
InstallRefusal refusalOf(const recovery::EntryFields& fields)
{
    const auto entry = RecoveryEntry::fromFields(fields);
    EXPECT_FALSE(entry.has_value());
    return entry ? InstallRefusal::Flash : entry.error();
}

// uses-cert: stamp GOLD 70E1-C410-32DB-2C74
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

// uses-cert: stamp GOLD 2E9D-4D6E-CA3D-8EC8
TEST(RecoveryEntry, RefusesAnAddressOutsideTheReleaseFolder)
{
    for (const std::string_view url : kRefusedUrls) {
        auto fields = goodFields();
        fields.url = url;
        EXPECT_EQ(refusalOf(fields), InstallRefusal::BadUrl) << url;
    }
}

// uses-cert: stamp GOLD AD9F-7629-89C5-218B
TEST(RecoveryEntry, RefusesATextThatIsNoDigest)
{
    for (const std::string_view text : kRefusedDigests) {
        auto fields = goodFields();
        fields.sha256 = text;
        EXPECT_EQ(refusalOf(fields), InstallRefusal::BadDigest) << text;
    }
}

// uses-cert: stamp GOLD ED14-341A-7DAD-CB7C
TEST(RecoveryEntry, AcceptsAnImageAsLargeAsTheSlot)
{
    auto fields = goodFields();
    fields.size = kSlotBytes;

    EXPECT_TRUE(RecoveryEntry::fromFields(fields).has_value());
}

// uses-cert: stamp GOLD 6AE0-7500-ED42-4590
TEST(RecoveryEntry, RefusesAnEmptyImage)
{
    auto fields = goodFields();
    fields.size = kNoBytes;

    EXPECT_EQ(refusalOf(fields), InstallRefusal::BadSize);
}

// uses-cert: stamp GOLD E921-16FB-C206-0555
TEST(RecoveryEntry, RefusesAnImageLargerThanTheSlot)
{
    auto fields = goodFields();
    fields.size = kTooManyBytes;

    EXPECT_EQ(refusalOf(fields), InstallRefusal::TooBig);
}

// uses-cert: stamp GOLD BB6E-D3CE-AC12-3E96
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

// uses-cert: stamp GOLD EE2D-7B44-85DF-5F2E
TEST(RecoveryEntry, RefusesAnApprovedTextThatIsNoDigest)
{
    constexpr std::array<std::string_view, 2> listed = {kDigestHex, kVersion};
    auto fields = goodFields();
    fields.approved = listed;

    EXPECT_EQ(refusalOf(fields), InstallRefusal::BadDigest);
}

// uses-cert: stamp GOLD 5C6E-10BB-06D9-690C
TEST(RecoveryEntry, RefusesWithAnEmptyApprovedList)
{
    auto fields = goodFields();
    fields.approved = {};

    EXPECT_EQ(refusalOf(fields), InstallRefusal::NotListed);
}

// uses-cert: stamp GOLD DFC3-FEDD-DF5A-C2E4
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

// uses-cert: stamp GOLD 8502-F357-6377-47EE
TEST(RecoveryEntry, RefusesATextThatIsNoVersion)
{
    for (const std::string_view text : kRefusedVersions) {
        auto fields = goodFields();
        fields.version = text;
        EXPECT_EQ(refusalOf(fields), InstallRefusal::BadVersion) << text;
    }
}

}  // namespace
