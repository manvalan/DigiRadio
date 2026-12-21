// uses-cert: stamp-file GOLD 58A1-942F-7101-64F2
/// @file
/// Exact text of the "radio" member of the health card.

#include <gtest/gtest.h>

#include "boot/json_constants.hpp"
#include "health_test_constants.hpp"
#include "radio_health/health_member.hpp"

namespace {

using radio_health::renderRadioMember;

// uses-cert: stamp GOLD 82D6-C8E0-3388-FF98
TEST(RadioMember, saysOnlyThatTheAnalogSideIsOff)
{
    radio::RadioHealth health{};
    health.chip.booted = true;
    health.lastError = radio::RadioError::Bus;
    EXPECT_EQ(renderRadioMember(health), R"({"analog":false})");
    EXPECT_EQ(renderRadioMember(health), boot::kJsonRadioAnalogOff);
}

// uses-cert: stamp GOLD 8010-F007-786B-D215
TEST(RadioMember, tellsTheBandAndTheBootOfAPoweredRadio)
{
    radio::RadioHealth health{};
    health.analog = true;
    EXPECT_EQ(renderRadioMember(health),
              R"({"analog":true,"band":"none","booted":false,"boot_ms":0})");
    health.chip = radio::RadioBoot{radio::RadioBand::Fm, true,
                                   radio_test::kSampleBootMs};
    EXPECT_EQ(renderRadioMember(health),
              R"({"analog":true,"band":"fm","booted":true,"boot_ms":260})");
}

}  // namespace
