// uses-cert: stamp-file GOLD 689E-8FCA-9F13-DD0F
/// @file
/// Test of the start of the network task.

#include <gtest/gtest.h>

#include "boot_shell/fake_timing_apis.hpp"
#include "bridge_fakes.hpp"
#include "dsp/sigma_server.hpp"
#include "sigma_shell/lwip_sigma_listener.hpp"
#include "sigma_shell/sigma_shell_constants.hpp"
#include "sigma_shell/sigma_task.hpp"

namespace sigma_shell {
namespace {

// uses-cert: stamp GOLD D970-DC76-D01E-13BA
TEST(SigmaTask, StartsOneTaskForTheServer)
{
    dsp::test::DspSideRig rig;
    dsp::SigmaConnectionLoop loop{rig.exchange, rig.control};
    LwipSigmaListener listener;
    dsp::SigmaServer server{listener, loop, rig.control, dsp::TcpPort{0}};
    boot_shell_test::FakeEspTaskApi tasks;
    ASSERT_TRUE(startSigmaTask(tasks, server).has_value());
    ASSERT_TRUE(tasks.started().has_value());
    EXPECT_EQ(tasks.started()->context, &server);
    EXPECT_STREQ(tasks.started()->name, kSigmaTaskName);
}

}  // namespace
}  // namespace sigma_shell
