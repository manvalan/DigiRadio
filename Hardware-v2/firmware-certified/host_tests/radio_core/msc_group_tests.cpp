// uses-cert: stamp-file GOLD 9B6B-9AD6-3147-CEAF
/// @file
/// Host tests of the MSC data groups.

#include <algorithm>

#include <gtest/gtest.h>

#include "radio/msc_group.hpp"
#include "slide_groups.hpp"

namespace {

using namespace radio_test;

// uses-cert: stamp GOLD DAAB-9930-AE71-25A9
bool isRefused(const Octets& group)
{
    return !radio::parseMscGroup(group).has_value();
}

/// A sound group with one byte changed, sealed again.
// uses-cert: stamp GOLD E5C7-B7B9-F5D8-FC3B
Octets resealed(std::size_t at, std::uint8_t value)
{
    Octets group = unsealedOf({}, octetsOf("abc"));
    group[at] = static_cast<std::byte>(value);
    return sealed(group);
}

// uses-cert: stamp GOLD 9EE5-52AA-7B08-310A
TEST(MscGroup, CrcMatchesTheKnownValue)
{
    Octets bytes = octetsOf("123456789");
    putWord(bytes, kCrcCheckValue);
    EXPECT_TRUE(radio::mscCrcMatches(bytes));
    bytes.front() ^= std::byte{1};
    EXPECT_FALSE(radio::mscCrcMatches(bytes));
    EXPECT_FALSE(radio::mscCrcMatches(Octets{}));
}

// uses-cert: stamp GOLD 45D4-60EF-FAE4-7CCE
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

// uses-cert: stamp GOLD 9364-9FEB-6B2A-733D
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

// uses-cert: stamp GOLD 632E-7FB9-5EBE-4789
TEST(MscGroup, RefusesAWrongCrc)
{
    Octets bytes = groupOf({}, octetsOf("abc"));
    bytes.back() ^= std::byte{1};
    EXPECT_TRUE(isRefused(bytes));
}

// uses-cert: stamp GOLD 08D4-B50D-3074-AD31
TEST(MscGroup, NeedsCrcSegmentAndAccessFlags)
{
    for (const std::uint8_t flags :
         {kGroupNoCrcFlags, kGroupNoSegmentFlags, kGroupNoAccessFlags}) {
        EXPECT_TRUE(isRefused(groupOf({.flags = flags}, octetsOf("a"))));
    }
}

// uses-cert: stamp GOLD 59FB-EC9D-6DEF-6AA5
TEST(MscGroup, RefusesAnotherType)
{
    EXPECT_TRUE(
        isRefused(groupOf({.type = kTypeDirectory}, octetsOf("a"))));
}

// uses-cert: stamp GOLD E1F7-9DEA-C104-5F7C
TEST(MscGroup, RefusesABrokenAccessFieldOrSize)
{
    EXPECT_TRUE(isRefused(resealed(kAccessAt, kGroupAccessNoId)));
    EXPECT_TRUE(isRefused(resealed(kAccessAt, kGroupAccessShort)));
    EXPECT_TRUE(isRefused(resealed(kAccessAt, kGroupAccessLong)));
    EXPECT_TRUE(isRefused(resealed(kSizeAt, 0)));
}

// uses-cert: stamp GOLD 239F-3A20-C85B-4CBD
TEST(MscGroup, NumbersStopAt1023)
{
    EXPECT_FALSE(
        isRefused(groupOf({.number = kTopSegment}, octetsOf("a"))));
    EXPECT_TRUE(
        isRefused(groupOf({.number = kPastSegment}, octetsOf("a"))));
}

// uses-cert: stamp GOLD D020-AADA-CFC9-E9C0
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
