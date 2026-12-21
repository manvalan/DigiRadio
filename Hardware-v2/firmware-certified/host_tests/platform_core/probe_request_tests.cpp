// uses-cert: stamp-file GOLD 3E8D-A3B9-00F9-4B32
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
// uses-cert: stamp GOLD 73A3-9EB8-DA2E-73F7
bool isRefused(const ProbeFields& fields)
{
    const auto request = ProbeRequest::parse(fields);
    return !request && request.error() == PlatformError::BadArgument;
}

}  // namespace

// uses-cert: stamp GOLD 2750-2622-A2ED-D3F8
TEST(ProbeRequest, ValidFieldsGiveTheirValues)
{
    const auto request = ProbeRequest::parse({"3", "1", "1"});
    ASSERT_TRUE(request.has_value());
    EXPECT_EQ(request->gpio(), platform_test::kTestGpio);
    EXPECT_EQ(request->level(), 1);
    EXPECT_EQ(request->durationMs(), platform_test::kTestMinMs);
}

// uses-cert: stamp GOLD 5954-5EE0-F115-191C
TEST(ProbeRequest, RefusesGpioThatIsNotAPlainDecimal)
{
    for (const std::string_view gpio :
         {"19abc", "61.0", "0x13", "+19", " 19", "19%00", "", "3 ", "-3",
          "3a", "0003", "257"}) {
        EXPECT_TRUE(isRefused({gpio, "1", "1"})) << gpio;
    }
    EXPECT_TRUE(isRefused({std::string_view{}, "1", "1"}));
    EXPECT_TRUE(isRefused({std::string_view{"3\0", 2}, "1", "1"}));
}

// uses-cert: stamp GOLD 224B-83B6-1A80-3BF6
TEST(ProbeRequest, RefusesPinsOutsideTheAllowedList)
{
    EXPECT_TRUE(isRefused({"19", "1", "1"}));
    EXPECT_TRUE(isRefused({"61", "1", "1"}));
    EXPECT_TRUE(isRefused({"4", "1", "1"}));
}

// uses-cert: stamp GOLD AD70-98A6-C71D-9A5F
TEST(ProbeRequest, OnlyAllowedPinsAreProbeGpios)
{
    EXPECT_TRUE(platform::isProbeGpio(platform_test::kTestGpio));
    EXPECT_FALSE(platform::isProbeGpio(platform::kPinEnableAnalog));
    EXPECT_FALSE(platform::isProbeGpio(platform::kPinBootButton));
    EXPECT_FALSE(platform::isProbeGpio(platform_test::kTestForbiddenGpio));
}

// uses-cert: stamp GOLD 1288-AA19-98F3-6DA5
TEST(ProbeRequest, AcceptsBothLevelsAndNothingElse)
{
    EXPECT_FALSE(isRefused({"3", "0", "1"}));
    for (const std::string_view level : {"2", "", "01", "00", "+1", "high"}) {
        EXPECT_TRUE(isRefused({"3", level, "1"})) << level;
    }
}

// uses-cert: stamp GOLD F12F-ADA3-9DDA-8BB0
TEST(ProbeRequest, RefusesSecondsOutOfRange)
{
    for (const std::string_view seconds :
         {"0", "301", "", "1.5", "-1", "1s", "1000"}) {
        EXPECT_TRUE(isRefused({"3", "1", seconds})) << seconds;
    }
}

// uses-cert: stamp GOLD B69C-DB40-26F9-0ACE
TEST(ProbeRequest, AcceptsTheLongestDuration)
{
    const auto request = ProbeRequest::parse({"3", "1", "300"});
    ASSERT_TRUE(request.has_value());
    EXPECT_EQ(request->durationMs(), platform_test::kTestMaxMs);
}
