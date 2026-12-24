// uses-cert: stamp-file GOLD EB9F-D4DE-C8BE-6C2B
/// @file
/// Host tests of the MOT header.

#include <string>

#include <gtest/gtest.h>

#include "mot_headers.hpp"
#include "radio/mot_header.hpp"

namespace {

using namespace radio_test;

// uses-cert: stamp GOLD CD28-EE82-95E3-F6B4
Octets namedWith(const Octets& params, const CoreSpec& spec = CoreSpec())
{
    return headerOf(spec, joined(nameParam("a.jpg"), params));
}

// uses-cert: stamp GOLD 171B-F104-F4E6-6302
bool isRefused(const Octets& header)
{
    return !radio::parseMotHeader(header).has_value();
}

// uses-cert: stamp GOLD 2C7F-4AAF-0022-71F9
radio::TriggerTime triggerOfHeader(const Octets& params)
{
    const auto header = radio::parseMotHeader(namedWith(params));
    EXPECT_TRUE(header);
    return header.value_or(radio::MotHeader{}).trigger;
}

// uses-cert: stamp GOLD 6E4A-963A-EA6B-CB79
TEST(MotHeader, ReadsSizeTypeAndName)
{
    const auto header = radio::parseMotHeader(
        namedWith({}, {.body = kLargestBody, .subtype = kPng}));
    ASSERT_TRUE(header);
    EXPECT_EQ(header->body.value(), kLargestBody);
    EXPECT_EQ(header->image, radio::ImageType::Png);
    EXPECT_EQ(header->trigger, radio::TriggerTime{radio::TriggerAbsent{}});
}

// uses-cert: stamp GOLD 44AB-996C-1EAD-5B9A
TEST(MotHeader, RefusesAnEmptyOrTooLargeBody)
{
    EXPECT_TRUE(isRefused(namedWith({}, {.body = 0})));
    EXPECT_TRUE(isRefused(namedWith({}, {.body = kTooLargeBody})));
}

// uses-cert: stamp GOLD 1C09-69FE-18DB-F876
TEST(MotHeader, TakesOnlyJpegAndPng)
{
    EXPECT_FALSE(isRefused(namedWith({}, {.subtype = kJfif})));
    EXPECT_TRUE(isRefused(namedWith({}, {.subtype = kBmp})));
    EXPECT_TRUE(isRefused(namedWith({}, {.type = kText})));
}

// uses-cert: stamp GOLD CAE7-8543-F7E6-023B
TEST(MotHeader, TakesAHeaderUpdateWithoutBody)
{
    const auto update = radio::parseMotHeader(namedWith(
        {}, {.body = 0, .type = kTransportType, .subtype = 0}));
    ASSERT_TRUE(update);
    EXPECT_EQ(update->kind, radio::HeaderKind::Update);
}

// uses-cert: stamp GOLD 05B3-CA68-6C0C-0621
TEST(MotHeader, NeedsAContentName)
{
    EXPECT_TRUE(isRefused(headerOf({}, {})));
    Octets empty;
    putByte(empty, kNameOne);
    putByte(empty, kLatinSet);
    EXPECT_TRUE(isRefused(headerOf({}, empty)));
}

// uses-cert: stamp GOLD C499-D910-C2EE-AEC2
TEST(MotHeader, HeaderSizeMustMatch)
{
    Octets header = namedWith({});
    header.pop_back();
    EXPECT_TRUE(isRefused(header));
    EXPECT_TRUE(isRefused(Octets{}));
}

// uses-cert: stamp GOLD AA83-E1B1-7691-834C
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

// uses-cert: stamp GOLD 78FA-B943-F8D8-14DD
TEST(MotHeader, ReadsALengthOfFifteenBits)
{
    const std::string name(kManyNameBytes, 'x');
    EXPECT_FALSE(isRefused(headerOf({}, nameParam(name))));
}

// uses-cert: stamp GOLD D83E-8617-3122-E750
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

// uses-cert: stamp GOLD 2926-9CB1-7707-07A4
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

// uses-cert: stamp GOLD 8F0B-D625-C74B-0E38
TEST(MotHeader, TriggerNowIgnoresTheTime)
{
    EXPECT_EQ(triggerOfHeader(timeParam(kDay | kNoon)),
              radio::TriggerTime{radio::TriggerNow{}});
}

// uses-cert: stamp GOLD FF3F-8A0C-4C8F-B861
TEST(MotHeader, ReadsTheShortAndTheLongUtcTime)
{
    EXPECT_EQ(triggerOfHeader(timeParam(kValid | kDay | kNoon)),
              radio::TriggerTime{core::Delay<core::s>(kNoonEpoch)});
    EXPECT_EQ(
        triggerOfHeader(longTimeParam(kValid | kDay | kNoon, kSeconds56)),
        radio::TriggerTime{core::Delay<core::s>(kNoonEpochSeconds)});
}

// uses-cert: stamp GOLD 002F-5AE5-174A-1DF3
TEST(MotHeader, RefusesABrokenTime)
{
    EXPECT_TRUE(isRefused(namedWith(timeParam(kValid | kUtcLong))));
    EXPECT_TRUE(isRefused(namedWith(timeParam(kValid | kBadHour))));
    EXPECT_TRUE(isRefused(namedWith(timeParam(kValid | kBadMinute))));
    EXPECT_TRUE(
        isRefused(namedWith(longTimeParam(kValid | kDay, kSeconds60))));
}

}  // namespace
