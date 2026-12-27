// uses-cert: stamp-file GOLD 9E6C-344D-A385-B7EA
/// @file
/// Another task takes the sound over, stops and reads while the services
/// loop ticks the runner; to be run under the thread sanitizer too.

#include <gtest/gtest.h>

#include <thread>

#include "alarm_runner_rig.hpp"

// uses-cert: stamp GOLD D26A-E1CD-FD8D-2682
TEST(AlarmRunnerThreads, ServesAnotherTaskWhileItTicks)
{
    using namespace alarm_test;
    RunnerRig rig;
    rig.add(svc::AlarmAction::TurnOn, kFirstMinute);
    std::thread other([&rig] {
        for (int call = 0; call < kThreadCalls; ++call) {
            rig.runner.userTookOver();
            rig.runner.stop();
            static_cast<void>(rig.runner.status());
            static_cast<void>(rig.runner.underWay());
        }
    });
    for (int round = 0; round < kThreadCalls; ++round) {
        rig.tick();
    }
    other.join();
    rig.runner.userTookOver();
    rig.tick();
    EXPECT_FALSE(rig.runner.underWay());
}
