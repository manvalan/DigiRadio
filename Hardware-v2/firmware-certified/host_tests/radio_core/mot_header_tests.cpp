// uses-cert: stamp-file GOLD 8D95-3008-A540-E9B6
/// @file
/// Host tests of the MOT header.

#include <string>

#include <gtest/gtest.h>

#include "mot_headers.hpp"
#include "radio/mot_header.hpp"

namespace {

using namespace radio_test;

// uses-cert: stamp GOLD 91A9-4CFD-0741-E484
Octets namedWith(const Octets& params, const CoreSpec& spec = CoreSpec())
{
    return headerOf(spec, joined(nameParam("a.jpg"), params));
}

// uses-cert: stamp GOLD 02C6-8863-A869-3952
bool isRefused(const Octets& header)
{
    return !radio::parseMotHeader(header).has_value();
}

// uses-cert: stamp GOLD D907-50AD-F582-9261
radio::TriggerTime triggerOfHeader(const Octets& params)
{
    const auto header = radio::parseMotHeader(namedWith(params));
    EXPECT_TRUE(header);
    return header.value_or(radio::MotHeader{}).trigger;
}

// uses-cert: stamp GOLD 2341-A506-0A90-65A6
TEST(MotHeader, ReadsSizeTypeAndName)
{
    const auto header = radio::parseMotHeader(
        namedWith({}, {.body = kLargestBody, .subtype = kPng}));
    ASSERT_TRUE(header);
    EXPECT_EQ(header->body.value(), kLargestBody);
    EXPECT_EQ(header->image, radio::ImageType::Png);
    EXPECT_EQ(header->trigger, radio::TriggerTime{radio::TriggerAbsent{}});
}

// uses-cert: stamp GOLD 470B-5408-3FE7-71AE
TEST(MotHeader, RefusesAnEmptyOrTooLargeBody)
{
    EXPECT_TRUE(isRefused(namedWith({}, {.body = 0})));
    EXPECT_TRUE(isRefused(namedWith({}, {.body = kTooLargeBody})));
}

// uses-cert: stamp GOLD B297-4715-A497-9A23
TEST(MotHeader, TakesOnlyJpegAndPng)
{
    EXPECT_FALSE(isRefused(namedWith({}, {.subtype = kJfif})));
    EXPECT_TRUE(isRefused(namedWith({}, {.subtype = kBmp})));
    EXPECT_TRUE(isRefused(namedWith({}, {.type = kText})));
}

// uses-cert: stamp GOLD 046A-1324-FD41-5645
TEST(MotHeader, TakesAHeaderUpdateWithoutBody)
{
    const auto update = radio::parseMotHeader(namedWith(
        {}, {.body = 0, .type = kTransportType, .subtype = 0}));
    ASSERT_TRUE(update);
    EXPECT_EQ(update->kind, radio::HeaderKind::Update);
}

// uses-cert: stamp GOLD 143F-B819-CE1D-5E38
TEST(MotHeader, NeedsAContentName)
{
    EXPECT_TRUE(isRefused(headerOf({}, {})));
    Octets empty;
    putByte(empty, kNameOne);
    putByte(empty, kLatinSet);
    EXPECT_TRUE(isRefused(headerOf({}, empty)));
}

// uses-cert: stamp GOLD 1592-6E3E-F524-8D5F
TEST(MotHeader, HeaderSizeMustMatch)
{
    Octets header = namedWith({});
    header.pop_back();
    EXPECT_TRUE(isRefused(header));
    EXPECT_TRUE(isRefused(Octets{}));
}

// uses-cert: stamp GOLD 69CF-F14F-7C46-DB14
TEST(MotHeader, TellsNamesApartToTheLastByte)
{
    std::string name(kLongNameBytes, 'x');
    const auto first =
        radio::parseMotHeader(headerOf({}, nameParam(name)));
    name.back() = 'y';
    const auto second =
        radio::parseMotHeader(headerOf({}, nameParam(name)));
    ASSERT_TRUE(first && second);
    EXPECT_FALSE(first->name == second->name);
}

// uses-cert: stamp GOLD D67C-E74B-6045-6291
TEST(MotHeader, ReadsALengthOfFifteenBits)
{
    const std::string name(kManyNameBytes, 'x');
    EXPECT_FALSE(isRefused(headerOf({}, nameParam(name))));
}

// uses-cert: stamp GOLD 886E-1CEF-DD92-ACBF
TEST(MotHeader, SkipsEveryOtherParameter)
{
    Octets others;
    putByte(others, kUnknownNone);
    putByte(others, kUnknownOne);
    putByte(others, 0);
    putByte(others, kUnknownFour);
    putLong(others, 0);
    putByte(others, kUnknownLong);
    putByte(others, 1);
    putByte(others, 0);
    EXPECT_FALSE(isRefused(namedWith(others)));
}

// uses-cert: stamp GOLD 7097-5832-A719-E312
TEST(MotHeader, RefusesACutParameter)
{
    for (const std::uint8_t first : {kUnknownOne, kUnknownFour,
                                     kUnknownLong}) {
        Octets cut;
        putByte(cut, first);
        EXPECT_TRUE(isRefused(namedWith(cut)));
    }
    Octets half;
    putByte(half, kUnknownLong);
    putByte(half, kExtendedLength);
    EXPECT_TRUE(isRefused(namedWith(half)));
}

// uses-cert: stamp GOLD B4FC-55F4-3818-63AA
TEST(MotHeader, TriggerNowIgnoresTheTime)
{
    EXPECT_EQ(triggerOfHeader(timeParam(kDay | kNoon)),
              radio::TriggerTime{radio::TriggerNow{}});
}

// uses-cert: stamp GOLD 6D06-1324-6497-0D26
TEST(MotHeader, ReadsTheShortAndTheLongUtcTime)
{
    EXPECT_EQ(triggerOfHeader(timeParam(kValid | kDay | kNoon)),
              radio::TriggerTime{core::Delay<core::s>(kNoonEpoch)});
    EXPECT_EQ(
        triggerOfHeader(longTimeParam(kValid | kDay | kNoon, kSeconds56)),
        radio::TriggerTime{core::Delay<core::s>(kNoonEpochSeconds)});
}

// uses-cert: stamp GOLD 436E-594F-28E6-43F8
TEST(MotHeader, RefusesABrokenTime)
{
    EXPECT_TRUE(isRefused(namedWith(timeParam(kValid | kUtcLong))));
    EXPECT_TRUE(isRefused(namedWith(timeParam(kValid | kBadHour))));
    EXPECT_TRUE(isRefused(namedWith(timeParam(kValid | kBadMinute))));
    EXPECT_TRUE(
        isRefused(namedWith(longTimeParam(kValid | kDay, kSeconds60))));
}

}  // namespace
