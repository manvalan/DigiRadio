// uses-cert: stamp-file GOLD B6A0-3E44-41BD-6D9B
/// @file
/// Host tests of the validated recovery entry of the manifest.

#include <array>
#include <span>
#include <string_view>

#include <gtest/gtest.h>

#include "recovery/recovery_entry.hpp"
#include "recovery_test_constants.hpp"

namespace {

using namespace recovery_test;
using recovery::InstallRefusal;
using recovery::RecoveryEntry;

constexpr std::array<std::string_view, 2> kApproved = {kOtherDigestHex,
                                                       kDigestHex};

/// Fields of an entry that passes every rule.
// uses-cert: stamp GOLD B050-59E9-0313-3B48
recovery::EntryFields goodFields()
{
    return {kUrl, kImageBytes, kDigestHex, kApproved};
}

/// Why the fields give no entry.
// uses-cert: stamp GOLD 4105-0CFE-2828-A716
InstallRefusal refusalOf(const recovery::EntryFields& fields)
{
    const auto entry = RecoveryEntry::fromFields(fields);
    EXPECT_FALSE(entry.has_value());
    return entry ? InstallRefusal::Flash : entry.error();
}

// uses-cert: stamp GOLD B8A7-F442-AD92-6C02
TEST(RecoveryEntry, KeepsTheCheckedFields)
{
    const auto entry = RecoveryEntry::fromFields(goodFields());

    ASSERT_TRUE(entry.has_value());
    EXPECT_EQ(entry->url().text(), kUrl);
    EXPECT_EQ(entry->size().value(), kImageBytes);
    EXPECT_EQ(entry->digest().bytes().front(), kFirstDigestByte);
    EXPECT_EQ(entry->digest().bytes()[1], kSecondDigestByte);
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

// uses-cert: stamp GOLD B3EA-BD93-380B-DE9E
TEST(RecoveryEntry, RefusesADigestThatIsNotApproved)
{
    constexpr std::array<std::string_view, 1> others = {kOtherDigestHex};
    auto fields = goodFields();
    fields.approved = others;

    EXPECT_EQ(refusalOf(fields), InstallRefusal::NotListed);
}

// uses-cert: stamp GOLD 5C6E-10BB-06D9-690C
TEST(RecoveryEntry, RefusesWithAnEmptyApprovedList)
{
    auto fields = goodFields();
    fields.approved = {};

    EXPECT_EQ(refusalOf(fields), InstallRefusal::NotListed);
}

}  // namespace
