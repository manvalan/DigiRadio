// uses-cert: stamp-file GOLD 7763-1EFA-4E6A-5170
/// @file
/// When the job of the installer is submitted.

#include <gtest/gtest.h>

#include "../recovery_core/installer_fakes.hpp"
#include "recovery_shell/recovery_periodic.hpp"
#include "recovery_shell/recovery_shell_constants.hpp"
#include "recovery_shell_test_constants.hpp"

namespace {

using namespace recovery_shell_test;

// uses-cert: stamp GOLD FE3A-A4A7-40C3-9018
class FakeSlot final : public net_shell::IJobSlot {
public:
    bool busy = false;
    int taken = 0;

    // uses-cert: stamp GOLD 7959-DE00-416D-1BDD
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

// uses-cert: stamp GOLD 0C12-C2B6-77EC-254C
class IdleJob final : public net_shell::IBackgroundJob {
public:
    // uses-cert: stamp GOLD 0572-EAC0-CC8E-1BF5
    void run() override {}
};

// uses-cert: stamp GOLD F9B4-C0D0-5CD3-5CED
struct Rig {
    recovery_test::FakeFacts facts;
    FakeSlot slot;
    IdleJob job;
    recovery_shell::RecoveryPeriodic periodic{{facts, slot, job}};
    core::Instant<core::ms> first{kFirstTick};
};

}  // namespace

// uses-cert: stamp GOLD 5A9D-A486-A32A-DA81
TEST(RecoveryPeriodic, SubmitsAtOnceThenOncePerInterval)
{
    Rig rig;

    rig.periodic.tick(rig.first);
    rig.periodic.tick(rig.first + recovery_shell::kRecoveryPollPeriod);
    EXPECT_EQ(rig.slot.taken, 1);

    rig.periodic.tick(rig.first + recovery_shell::kRecoveryInterval);
    EXPECT_EQ(rig.slot.taken, 2);
}

// uses-cert: stamp GOLD 1423-FF93-3ED2-F0FE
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

// uses-cert: stamp GOLD E72F-43DB-4829-4311
TEST(RecoveryPeriodic, ABusyWorkerIsAskedAgain)
{
    Rig rig;
    rig.slot.busy = true;
    rig.periodic.tick(rig.first);

    rig.slot.busy = false;
    rig.periodic.tick(rig.first);

    EXPECT_EQ(rig.slot.taken, 1);
}
