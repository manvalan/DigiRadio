// uses-cert: stamp-file GOLD FE2B-17A2-D2A0-172B
/// @file
/// The member of the health card about the access point.

#include <gtest/gtest.h>

#include <string>

#include "setup_ap/setup_ap_section.hpp"

namespace {

using setup_ap::ApFault;
using setup_ap::ApState;

/// What the section writes for a state and a fault.
// uses-cert: stamp GOLD CD52-CED5-8774-F2D0
std::string written(ApState state, ApFault fault)
{
    setup_ap::ApStateCell cell;
    cell.publish(state, fault);
    const setup_ap::SetupApSection section(cell);
    const auto value = section.renderValue();
    return value ? std::string(value->text()) : std::string();
}

// uses-cert: stamp GOLD D60E-DFFD-051B-FD59
TEST(SetupApSectionTest, IsNamedAfterTheAccessPoint)
{
    const setup_ap::ApStateCell cell;
    EXPECT_EQ(setup_ap::SetupApSection(cell).name().text(), "setup_ap");
}

// uses-cert: stamp GOLD E87A-52D2-6170-315F
TEST(SetupApSectionTest, SaysClosedAndOpenWithoutAFault)
{
    EXPECT_EQ(written(ApState::Off, ApFault::None),
              R"({"state":"off","fault":"none"})");
    EXPECT_EQ(written(ApState::On, ApFault::None),
              R"({"state":"on","fault":"none"})");
}

// uses-cert: stamp GOLD 69D7-6630-F5AD-43CF
TEST(SetupApSectionTest, SaysWhyTheOpeningFailed)
{
    EXPECT_EQ(written(ApState::Failed, ApFault::NoSecret),
              R"({"state":"failed","fault":"no_secret"})");
    EXPECT_EQ(written(ApState::Failed, ApFault::Radio),
              R"({"state":"failed","fault":"radio"})");
}

}  // namespace
