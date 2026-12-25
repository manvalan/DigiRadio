// uses-cert: stamp-file GOLD 0879-3D6C-7447-8674
/// @file
/// The busy flash that the consumers of the update state read.

#include <gtest/gtest.h>

#include "gate_rig.hpp"
#include "recovery_shell/flash_busy_state.hpp"
#include "recovery_shell/install_lock.hpp"

namespace {

using recovery_shell::FlashUser;

/// An update state that the test sets.
// uses-cert: stamp GOLD 9063-E737-C98E-E8C2
class UpdateFlag final : public boot::IOtaState {
public:
    bool running = false;

    // uses-cert: stamp GOLD 914A-FE58-0508-28A7
    bool inProgress() const override { return running; }
};

// uses-cert: stamp GOLD 9BBC-67D0-1B54-926C
struct Rig {
    UpdateFlag update;
    platform_test::FakePowerDomain power;
    recovery_shell::SlotClaim claim;
    recovery_shell::InstallLock lock{power.gate, claim};
    recovery_shell::FlashBusyState busy{update, claim};
};

}  // namespace

// uses-cert: stamp GOLD 5359-30A0-DD50-CD7D
TEST(FlashBusyState, IsIdleAtRest)
{
    const Rig rig;
    EXPECT_FALSE(rig.busy.inProgress());
}

// uses-cert: stamp GOLD 9E3F-23D8-3BF9-FB90
TEST(FlashBusyState, FollowsTheUpdate)
{
    Rig rig;
    rig.update.running = true;
    EXPECT_TRUE(rig.busy.inProgress());
    rig.update.running = false;
    EXPECT_FALSE(rig.busy.inProgress());
}

/// The download holds no slot: the installer is only announced.
// uses-cert: stamp GOLD 0847-FE43-481D-67BD
TEST(FlashBusyState, IsBusyFromTheDownloadOfTheInstaller)
{
    Rig rig;
    rig.lock.announce();
    EXPECT_TRUE(rig.busy.inProgress());
    rig.lock.withdraw();
    EXPECT_FALSE(rig.busy.inProgress());
}

// uses-cert: stamp GOLD 4B85-80EB-3173-36E5
TEST(FlashBusyState, IsBusyWhileTheInstallerHoldsTheSlot)
{
    Rig rig;
    rig.lock.take();
    EXPECT_TRUE(rig.busy.inProgress());
    rig.lock.release();
    EXPECT_FALSE(rig.busy.inProgress());
}

// uses-cert: stamp GOLD 0AAE-1E07-A684-8F13
TEST(FlashBusyState, StaysBusyWhileEitherOfTheTwoRuns)
{
    Rig rig;
    rig.update.running = true;
    rig.lock.announce();
    EXPECT_TRUE(rig.busy.inProgress());
    rig.update.running = false;
    EXPECT_TRUE(rig.busy.inProgress());
    rig.update.running = true;
    rig.lock.withdraw();
    EXPECT_TRUE(rig.busy.inProgress());
}

/// An upload is told by the update state, not by its claim of the slot.
// uses-cert: stamp GOLD 9BBD-B339-979A-049A
TEST(FlashBusyState, LeavesTheClaimOfAnUploadToTheUpdateState)
{
    Rig rig;
    ASSERT_TRUE(rig.claim.claim(FlashUser::Upload));
    EXPECT_FALSE(rig.busy.inProgress());
}
