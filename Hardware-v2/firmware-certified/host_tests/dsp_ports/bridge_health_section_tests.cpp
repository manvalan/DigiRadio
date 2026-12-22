// uses-cert: stamp-file GOLD 1BEE-46D4-56B4-8169
/// @file
/// Tests of the health member of the SigmaStudio+ bridge.

#include <gtest/gtest.h>

#include "bridge_fakes.hpp"
#include "dsp_ports/bridge_health_section.hpp"

namespace dsp_ports {
namespace {

// uses-cert: stamp GOLD 68FE-93DA-9FB9-9609
TEST(BridgeHealthSection, TellsAClosedBridgeWithTheFirmwareProgram)
{
    dsp::test::ControlRig rig;
    const BridgeHealthSection section{rig.control};
    EXPECT_EQ(section.name(), "sigma_bridge");
    EXPECT_EQ(section.renderValue(),
        R"({"bridge":"closed","program":"firmware","closed":"none"})");
}

// uses-cert: stamp GOLD FEB8-0474-D266-C85F
TEST(BridgeHealthSection, TellsAConnectedBridgeWithAForeignProgram)
{
    dsp::test::ControlRig rig;
    const BridgeHealthSection section{rig.control};
    ASSERT_TRUE(rig.open().has_value());
    ASSERT_TRUE(rig.control.connect(dsp::test::kBridgePeer).has_value());
    rig.origin.markForeign();
    EXPECT_EQ(section.renderValue(),
        R"({"bridge":"connected","program":"foreign","closed":"none"})");
}

}  // namespace
}  // namespace dsp_ports
