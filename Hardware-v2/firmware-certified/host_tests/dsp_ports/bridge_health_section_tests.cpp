// uses-cert: stamp-file GOLD 256F-D3C1-FD0A-5FEA
/// @file
/// Tests of the health member of the SigmaStudio+ bridge.

#include <gtest/gtest.h>

#include "../section_text.hpp"
#include "bridge_fakes.hpp"
#include "dsp_ports/bridge_health_section.hpp"

namespace dsp_ports {
namespace {

// uses-cert: stamp GOLD 0F9A-F9CC-6506-FE73
TEST(BridgeHealthSection, TellsAClosedBridgeWithTheFirmwareProgram)
{
    dsp::test::ControlRig rig;
    const BridgeHealthSection section{rig.control};
    EXPECT_EQ(section.name().text(), "sigma_bridge");
    EXPECT_EQ(boot_test::textOf(section.renderValue()),
        R"({"bridge":"closed","program":"firmware","closed":"none"})");
}

// uses-cert: stamp GOLD FFA2-F6D7-62BB-BFDE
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
