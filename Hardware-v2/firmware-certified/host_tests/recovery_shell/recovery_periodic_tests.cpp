// uses-cert: stamp-file GOLD DFB5-9C1D-9FBE-1244
/// @file
/// When the job of the installer is submitted.

#include <gtest/gtest.h>

#include "../recovery_core/installer_fakes.hpp"
#include "recovery_shell/recovery_periodic.hpp"
#include "recovery_shell/recovery_shell_constants.hpp"
#include "recovery_shell_test_constants.hpp"

namespace {

using namespace recovery_shell_test;

// uses-cert: stamp GOLD E478-E2EE-8483-8BEF
class FakeSlot final : public net_shell::IJobSlot {
public:
    bool busy = false;
    int taken = 0;

    // uses-cert: stamp GOLD FD8C-2A73-72E3-B501
    std::expected<void, api::PortFailure> submitJob(
        net_shell::IBackgroundJob&) override
    {
        if (busy) {
            return std::unexpected(api::PortFailure::Busy);
        }
        ++taken;
        return {};
    }
};

// uses-cert: stamp GOLD 9144-63F8-F6A8-6BAF
class IdleJob final : public net_shell::IBackgroundJob {
public:
    // uses-cert: stamp GOLD 59A9-8B1B-7674-6EBF
    void run() override {}
};

// uses-cert: stamp GOLD 34B1-7433-CB13-564F
struct Rig {
    recovery_test::FakeFacts facts;
    FakeSlot slot;
    IdleJob job;
    recovery_shell::RecoveryPeriodic periodic{{facts, slot, job}};
    core::Instant<core::ms> first{kFirstTick};
};

}  // namespace

// uses-cert: stamp GOLD 9436-0B26-FE36-44EE
TEST(RecoveryPeriodic, SubmitsAtOnceThenOncePerInterval)
{
    Rig rig;

    rig.periodic.tick(rig.first);
    rig.periodic.tick(rig.first + recovery_shell::kRecoveryPollPeriod);
    EXPECT_EQ(rig.slot.taken, 1);

    rig.periodic.tick(rig.first + recovery_shell::kRecoveryInterval);
    EXPECT_EQ(rig.slot.taken, 2);
}

// uses-cert: stamp GOLD AC1F-EF6F-548E-57DF
TEST(RecoveryPeriodic, ABoardNotReadyIsAskedAgainAtTheNextTick)
{
    Rig rig;
    rig.facts.now.analog = recovery::AnalogSection::On;
    rig.periodic.tick(rig.first);
    EXPECT_EQ(rig.slot.taken, 0);

    rig.facts.now.analog = recovery::AnalogSection::Off;
    rig.periodic.tick(rig.first + recovery_shell::kRecoveryPollPeriod);

    EXPECT_EQ(rig.slot.taken, 1);
}

// uses-cert: stamp GOLD E2E9-A64F-8A33-58B0
TEST(RecoveryPeriodic, ABusyWorkerIsAskedAgain)
{
    Rig rig;
    rig.slot.busy = true;
    rig.periodic.tick(rig.first);

    rig.slot.busy = false;
    rig.periodic.tick(rig.first);

    EXPECT_EQ(rig.slot.taken, 1);
}
