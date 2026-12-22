// uses-cert: stamp-file GOLD AF90-E79C-E6DE-F4DA
/// @file
/// Host tests of the MSC data groups.

#include <algorithm>

#include <gtest/gtest.h>

#include "radio/msc_group.hpp"
#include "slide_groups.hpp"

namespace {

using namespace radio_test;

// uses-cert: stamp GOLD 7420-19F8-102A-A191
bool isRefused(const Octets& group)
{
    return !radio::parseMscGroup(group).has_value();
}

/// A sound group with one byte changed, sealed again.
// uses-cert: stamp GOLD 0873-47D8-ABA4-1A74
Octets resealed(std::size_t at, std::uint8_t value)
{
    Octets group = unsealedOf({}, octetsOf("abc"));
    group[at] = static_cast<std::byte>(value);
    return sealed(group);
}

// uses-cert: stamp GOLD 3789-4617-5A4F-8AFB
TEST(MscGroup, CrcMatchesTheKnownValue)
{
    Octets bytes = octetsOf("123456789");
    putWord(bytes, kCrcCheckValue);
    EXPECT_TRUE(radio::mscCrcMatches(bytes));
    bytes.front() ^= std::byte{1};
    EXPECT_FALSE(radio::mscCrcMatches(bytes));
    EXPECT_FALSE(radio::mscCrcMatches(Octets{}));
}

// uses-cert: stamp GOLD 75EB-B030-A090-311A
TEST(MscGroup, ReadsTheSessionAndTheSegment)
{
    const Octets payload = octetsOf("abc");
    const Octets bytes =
        groupOf({.number = kSomeSegment, .last = true}, payload);
    const auto group = radio::parseMscGroup(bytes);
    ASSERT_TRUE(group);
    EXPECT_EQ(group->type, radio::MotGroupType::Body);
    EXPECT_EQ(group->number.value(), kSomeSegment);
    EXPECT_EQ(group->end, radio::SegmentEnd::Last);
    EXPECT_EQ(group->id, radio::TransportId{kTransport});
    EXPECT_TRUE(std::ranges::equal(group->segment, payload));
}

// uses-cert: stamp GOLD FF3D-CA09-2747-B9E4
TEST(MscGroup, ReadsAHeaderGroupWithExtension)
{
    const Octets bytes = groupOf(
        {.type = kTypeHeader,
         .last = false,
         .flags = kGroupFlags | kGroupExtensionFlag},
        octetsOf("h"));
    const auto group = radio::parseMscGroup(bytes);
    ASSERT_TRUE(group);
    EXPECT_EQ(group->type, radio::MotGroupType::Header);
    EXPECT_EQ(group->end, radio::SegmentEnd::More);
    EXPECT_EQ(group->segment.size(), 1U);
}

// uses-cert: stamp GOLD DEF0-EA91-C909-E9D7
TEST(MscGroup, RefusesAWrongCrc)
{
    Octets bytes = groupOf({}, octetsOf("abc"));
    bytes.back() ^= std::byte{1};
    EXPECT_TRUE(isRefused(bytes));
}

// uses-cert: stamp GOLD 8CDF-6DE3-7488-4457
TEST(MscGroup, NeedsCrcSegmentAndAccessFlags)
{
    for (const std::uint8_t flags :
         {kGroupNoCrcFlags, kGroupNoSegmentFlags, kGroupNoAccessFlags}) {
        EXPECT_TRUE(isRefused(groupOf({.flags = flags}, octetsOf("a"))));
    }
}

// uses-cert: stamp GOLD 555E-E991-7CEA-26E9
TEST(MscGroup, RefusesAnotherType)
{
    EXPECT_TRUE(
        isRefused(groupOf({.type = kTypeDirectory}, octetsOf("a"))));
}

// uses-cert: stamp GOLD 475A-9A3F-D749-2914
TEST(MscGroup, RefusesABrokenAccessFieldOrSize)
{
    EXPECT_TRUE(isRefused(resealed(kAccessAt, kGroupAccessNoId)));
    EXPECT_TRUE(isRefused(resealed(kAccessAt, kGroupAccessShort)));
    EXPECT_TRUE(isRefused(resealed(kAccessAt, kGroupAccessLong)));
    EXPECT_TRUE(isRefused(resealed(kSizeAt, 0)));
}

// uses-cert: stamp GOLD C294-05BB-E2EF-30CD
TEST(MscGroup, NumbersStopAt1023)
{
    EXPECT_FALSE(
        isRefused(groupOf({.number = kTopSegment}, octetsOf("a"))));
    EXPECT_TRUE(
        isRefused(groupOf({.number = kPastSegment}, octetsOf("a"))));
}

// uses-cert: stamp GOLD 9599-5E1D-31BA-8B9F
TEST(MscGroup, RefusesEveryCut)
{
    const Octets open = unsealedOf({}, octetsOf("abc"));
    for (std::size_t size = 0; size < open.size(); ++size) {
        const Octets cut(open.begin(), open.begin() + size);
        EXPECT_TRUE(isRefused(cut));
        EXPECT_TRUE(isRefused(sealed(cut)));
    }
}

}  // namespace
