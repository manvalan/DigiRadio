// uses-cert: stamp-file GOLD AFD5-46F8-EA66-E30B
/// @file
/// The member of the health card about the access point.

#include <gtest/gtest.h>

#include <string>

#include "setup_ap/setup_ap_section.hpp"

namespace {

using setup_ap::ApFault;
using setup_ap::ApState;

/// What the section writes for a state and a fault.
// uses-cert: stamp GOLD CC42-7659-589E-4061
std::string written(ApState state, ApFault fault)
{
    setup_ap::ApStateCell cell;
    cell.publish(state, fault);
    const setup_ap::SetupApSection section(cell);
    const auto value = section.renderValue();
    return value ? std::string(value->text()) : std::string();
}

// uses-cert: stamp GOLD A73F-3974-5041-532C
TEST(SetupApSectionTest, IsNamedAfterTheAccessPoint)
{
    const setup_ap::ApStateCell cell;
    EXPECT_EQ(setup_ap::SetupApSection(cell).name().text(), "setup_ap");
}

// uses-cert: stamp GOLD 5948-7057-2ACA-EB75
TEST(SetupApSectionTest, SaysClosedAndOpenWithoutAFault)
{
    EXPECT_EQ(written(ApState::Off, ApFault::None),
              R"({"state":"off","fault":"none"})");
    EXPECT_EQ(written(ApState::On, ApFault::None),
              R"({"state":"on","fault":"none"})");
}

// uses-cert: stamp GOLD 80F6-D275-2365-29E2
TEST(SetupApSectionTest, SaysWhyTheOpeningFailed)
{
    EXPECT_EQ(written(ApState::Failed, ApFault::NoSecret),
              R"({"state":"failed","fault":"no_secret"})");
    EXPECT_EQ(written(ApState::Failed, ApFault::Radio),
              R"({"state":"failed","fault":"radio"})");
}

}  // namespace
