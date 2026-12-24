// uses-cert: stamp-file GOLD 0B0C-9921-4CFB-9E08
/// @file
/// Host tests of the probe request parser.

#include <string_view>

#include <gtest/gtest.h>

#include "platform/board_constants.hpp"
#include "platform/probe_request.hpp"
#include "probe_test_constants.hpp"

namespace {

using platform::PlatformError;
using platform::ProbeFields;
using platform::ProbeRequest;

/// Whether the parser refuses the fields with BadArgument.
// uses-cert: stamp GOLD 9B1B-7B5F-6772-D121
bool isRefused(const ProbeFields& fields)
{
    const auto request = ProbeRequest::parse(fields);
    return !request && request.error() == PlatformError::BadArgument;
}

}  // namespace

// uses-cert: stamp GOLD 200B-0041-4F64-9A95
TEST(ProbeRequest, ValidFieldsGiveTheirValues)
{
    const auto request = ProbeRequest::parse({"3", "1", "1"});
    ASSERT_TRUE(request.has_value());
    EXPECT_EQ(request->gpio(), platform_test::kTestGpio);
    EXPECT_EQ(request->level(), core::PinLevel::High);
    EXPECT_EQ(request->duration().value(), platform_test::kTestMin);
}

// uses-cert: stamp GOLD 85B1-A02A-5F50-6BFB
TEST(ProbeRequest, RefusesGpioThatIsNotAPlainDecimal)
{
    for (const std::string_view gpio :
         {"19abc", "61.0", "0x13", "+19", " 19", "19%00", "", "3 ", "-3",
          "3a", "0003", "257", "01", "007", "03", "00"}) {
        EXPECT_TRUE(isRefused({gpio, "1", "1"})) << gpio;
    }
    EXPECT_TRUE(isRefused({std::string_view{}, "1", "1"}));
    EXPECT_TRUE(isRefused({std::string_view{"3\0", 2}, "1", "1"}));
}

// uses-cert: stamp GOLD 1DA7-A366-9FAC-1A62
TEST(ProbeRequest, RefusesPinsOutsideTheAllowedList)
{
    EXPECT_TRUE(isRefused({"19", "1", "1"}));
    EXPECT_TRUE(isRefused({"61", "1", "1"}));
    EXPECT_TRUE(isRefused({"4", "1", "1"}));
}

// uses-cert: stamp GOLD 3E95-3DBD-2753-5B4D
TEST(ProbeRequest, OnlyAllowedPinsAreProbeGpios)
{
    EXPECT_TRUE(platform::isProbeGpio(platform_test::kTestGpio));
    EXPECT_FALSE(platform::isProbeGpio(platform::kPinEnableAnalog));
    EXPECT_FALSE(platform::isProbeGpio(platform::kPinBootButton));
    EXPECT_FALSE(platform::isProbeGpio(platform_test::kTestForbiddenGpio));
}

// uses-cert: stamp GOLD D1E3-DB96-3959-4ABA
TEST(ProbeRequest, AcceptsBothLevelsAndNothingElse)
{
    EXPECT_FALSE(isRefused({"3", "0", "1"}));
    for (const std::string_view level : {"2", "", "01", "00", "+1", "high"}) {
        EXPECT_TRUE(isRefused({"3", level, "1"})) << level;
    }
}

// uses-cert: stamp GOLD 5822-FE32-7D5E-C872
TEST(ProbeRequest, RefusesSecondsOutOfRange)
{
    for (const std::string_view seconds :
         {"0", "301", "", "1.5", "-1", "1s", "1000", "020", "01", "007"}) {
        EXPECT_TRUE(isRefused({"3", "1", seconds})) << seconds;
    }
}

// uses-cert: stamp GOLD 6B7A-6435-75C6-BFBE
TEST(ProbeRequest, AcceptsTheLongestDuration)
{
    const auto request = ProbeRequest::parse({"3", "1", "300"});
    ASSERT_TRUE(request.has_value());
    EXPECT_EQ(request->duration().value(), platform_test::kTestMax);
}
