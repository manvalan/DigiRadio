// uses-cert: stamp-file GOLD FFA8-A45A-57B6-28BF
/// @file
/// Exact text of the "radio" member of the health card.

#include <gtest/gtest.h>

#include "boot/json_constants.hpp"
#include "radio_health/health_member.hpp"

namespace {

using radio_health::renderRadioMember;

// uses-cert: stamp GOLD 6DC6-3CDC-57A1-406C
TEST(RadioMember, saysOnlyThatTheAnalogSideIsOff)
{
    radio::RadioHealth health{};
    health.chip.booted = true;
    health.lastError = radio::RadioError::Bus;
    EXPECT_EQ(renderRadioMember(health), R"({"analog":false})");
    EXPECT_EQ(renderRadioMember(health), boot::kJsonRadioAnalogOff);
}

}  // namespace
