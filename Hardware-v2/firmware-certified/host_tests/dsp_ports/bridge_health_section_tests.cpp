// uses-cert: stamp-file GOLD DD10-6580-A623-D172
/// @file
/// Tests of the health member of the SigmaStudio+ bridge.

#include <gtest/gtest.h>

#include "../section_text.hpp"
#include "bridge_fakes.hpp"
#include "dsp_ports/bridge_health_section.hpp"

namespace dsp_ports {
namespace {

// uses-cert: stamp GOLD 8A38-6BBE-5580-B20B
TEST(BridgeHealthSection, TellsAClosedBridgeWithTheFirmwareProgram)
{
    dsp::test::ControlRig rig;
    const BridgeHealthSection section{rig.control};
    EXPECT_EQ(section.name().text(), "sigma_bridge");
    EXPECT_EQ(boot_test::textOf(section.renderValue()),
        R"({"bridge":"closed","program":"firmware","closed":"none"})");
}

// uses-cert: stamp GOLD 68D7-9C5C-FBBB-73A8
TEST(BridgeHealthSection, TellsAConnectedBridgeWithAForeignProgram)
{
    dsp::test::ControlRig rig;
    const BridgeHealthSection section{rig.control};
    ASSERT_TRUE(rig.open().has_value());
    ASSERT_TRUE(rig.control.connect(dsp::test::kBridgePeer).has_value());
    rig.origin.markForeign();
    EXPECT_EQ(boot_test::textOf(section.renderValue()),
        R"({"bridge":"connected","program":"foreign","closed":"none"})");
}

}  // namespace
}  // namespace dsp_ports
