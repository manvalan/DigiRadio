// uses-cert: stamp-file GOLD C98D-FEED-20B5-5851
/// @file
/// Host tests of the sleep kept of the Wi-Fi station, given to the driver
/// by the services task and by the start of the station (§15 in
/// elementi/rete-lenta-scheda1.md).

#include <cstdint>

#include <gtest/gtest.h>

#include "boot/boot_error.hpp"
#include "boot/kept_power_save.hpp"
#include "boot/power_save_constants.hpp"
#include "boot/roam_types.hpp"

#include "fake_driver_sleep.hpp"
#include "power_save_test_constants.hpp"

namespace {

using boot::StationPowerSave;
using power_save_test::FakeDriverSleep;
using power_save_test::Taken;

/// A keeper over a fake driver that can reach back into it.
// uses-cert: stamp GOLD F4F3-265B-3C7C-0E36
struct KeeperRig {
    /// Lets the driver apply the pending sleeps to the keeper.
    // uses-cert: stamp GOLD 9AD7-B050-458C-6014
    KeeperRig() noexcept { driver.keeper = &keeper; }

    /// The driver.
    FakeDriverSleep driver;
    /// The keeper under test.
    boot::KeptPowerSave keeper{driver};
};

/// Queues changes of the sleep, one inside each set of the driver, each
/// the opposite of the sleep kept before it: awake first, since the sleep
/// kept at the start is the modem sleep.
// uses-cert: stamp GOLD 916B-DA9C-B3B8-2371
void queueChanges(FakeDriverSleep& driver, std::uint32_t count)
{
    for (std::uint32_t change = 0; change < count; ++change) {
        const bool awake = change % 2 == 0;
        driver.pending.push_back(awake ? StationPowerSave::None
                                       : StationPowerSave::MinModem);
    }
}

}  // namespace

/// The start reads the modem sleep; the services task keeps and gives
/// the awake one; only then the driver takes the modem sleep of the start.
/// The start sees the change and gives the awake one again.
// uses-cert: stamp GOLD C86A-5FB8-64BC-1CB0
TEST(KeptPowerSave, AnIntertwinedApplyLeavesTheDriverOnTheNewSleep)
{
    KeeperRig rig;
    rig.driver.pending.push_back(StationPowerSave::None);
    EXPECT_TRUE(rig.keeper.applyKept());
    EXPECT_EQ(rig.driver.taken,
              (Taken{StationPowerSave::None, StationPowerSave::MinModem,
                     StationPowerSave::None}));
}

/// The services task gives the driver the awake sleep; before its set
/// returns, the station starts and gives the sleep kept. The last sleep the
/// driver takes is the awake one the services task kept: it is kept before
/// it is given, so the start reads it.
// uses-cert: stamp GOLD 9C9C-2218-09AA-8233
TEST(KeptPowerSave, AStartInsideAnApplyLeavesTheDriverOnTheKeptSleep)
{
    KeeperRig rig;
    rig.driver.starter = &rig.keeper;
    EXPECT_TRUE(rig.keeper.apply(StationPowerSave::None));
    EXPECT_EQ(rig.driver.taken,
              (Taken{StationPowerSave::None, StationPowerSave::None}));
}

/// The start gives the sleep at most three times: each change needs a new
/// reading of VBUS, and those come seconds apart.
// uses-cert: stamp GOLD 0761-7865-B4BB-8EB1
TEST(KeptPowerSave, TheStartGivesTheSleepAtMostThreeTimes)
{
    EXPECT_EQ(boot::kPowerSaveReapplyLimit,
              power_save_test::kExpectedReapplyLimit);
}

/// With nothing in between, the start gives the sleep kept once.
// uses-cert: stamp GOLD 15BE-B3D0-5AE6-42BD
TEST(KeptPowerSave, WithoutAChangeTheStartGivesTheSleepOnce)
{
    KeeperRig rig;
    EXPECT_TRUE(rig.keeper.applyKept());
    EXPECT_EQ(rig.driver.taken, Taken{StationPowerSave::MinModem});
}

/// A sleep asked before the station starts is no refusal (the shell reads
/// ESP_ERR_WIFI_NOT_INIT as a success) and is kept: the start gives it.
// uses-cert: stamp GOLD B040-C2D7-E4D1-D69F
TEST(KeptPowerSave, ASleepAskedBeforeTheStartIsGivenAtTheStart)
{
    KeeperRig rig;
    EXPECT_TRUE(rig.keeper.apply(StationPowerSave::None));
    EXPECT_TRUE(rig.keeper.applyKept());
    EXPECT_EQ(rig.driver.taken,
              (Taken{StationPowerSave::None, StationPowerSave::None}));
}

/// A sleep that changes during each of the rounds allowed is a failure of
/// the start, which the health shows through wifi.ps.
// uses-cert: stamp GOLD 4058-BD6A-5A60-3713
TEST(KeptPowerSave, ASleepThatNeverHoldsStillFailsAfterTheLimit)
{
    KeeperRig rig;
    queueChanges(rig.driver, boot::kPowerSaveReapplyLimit);
    const auto given = rig.keeper.applyKept();
    ASSERT_FALSE(given);
    EXPECT_EQ(given.error(), boot::BootError::PowerSaveFailed);
}

/// A sleep that holds still in the last round allowed is given.
// uses-cert: stamp GOLD C357-F814-2E24-2E27
TEST(KeptPowerSave, ASleepThatHoldsStillInTheLastRoundIsGiven)
{
    KeeperRig rig;
    queueChanges(rig.driver, boot::kPowerSaveReapplyLimit - 1);
    EXPECT_TRUE(rig.keeper.applyKept());
    EXPECT_TRUE(rig.driver.pending.empty());
}

/// A sleep the driver refuses is a PowerSaveFailed of the services task.
// uses-cert: stamp GOLD CEB3-E571-1817-41D8
TEST(KeptPowerSave, ARefusedApplyIsPowerSaveFailed)
{
    KeeperRig rig;
    rig.driver.refusing = true;
    const auto applied = rig.keeper.apply(StationPowerSave::None);
    ASSERT_FALSE(applied);
    EXPECT_EQ(applied.error(), boot::BootError::PowerSaveFailed);
}

/// A sleep the driver refuses at the start is given no second time.
// uses-cert: stamp GOLD 361C-BF7A-F959-89AD
TEST(KeptPowerSave, ARefusedStartIsPowerSaveFailedAndNotRepeated)
{
    KeeperRig rig;
    rig.driver.refusing = true;
    const auto given = rig.keeper.applyKept();
    ASSERT_FALSE(given);
    EXPECT_EQ(given.error(), boot::BootError::PowerSaveFailed);
    EXPECT_EQ(rig.driver.refusals, std::uint32_t{1});
}
