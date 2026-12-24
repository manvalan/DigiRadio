// uses-cert: stamp-file GOLD C4A6-B6A9-BE76-B099
/// @file
/// Host tests of the minimal mode: the safe image is needed and cannot be
/// had, so the board stays up, confirms nothing and never restarts by itself.

#include <cstddef>
#include <cstdint>

#include <gtest/gtest.h>

#include "application_fixtures.hpp"
#include "../instant_at.hpp"

namespace {

using test_time::at;

/// A board whose safe image cannot be activated.
// uses-cert: stamp GOLD 4F52-9980-46C6-962A
class MinimalModeTest : public ApplicationTest {
protected:
    // uses-cert: stamp GOLD 588C-D79B-3407-013D
    MinimalModeTest() { recovery_.control.failSelect(); }

    /// Makes this boot the one at which the guard asks for the safe image.
    // uses-cert: stamp GOLD 2E3E-9A46-CF52-BFB3
    void reachTheLimit()
    {
        guarding_.history.setLastReset(boot::ResetKind::Panic);
        guarding_.history.setAbnormalCount(boot::kMaxAbnormalResets - 1);
    }

    /// The boot ended in minimal mode: published, and no restart asked.
    // uses-cert: stamp GOLD 106E-CED0-B67E-3CCE
    void expectMinimal(
        const std::expected<boot::StartOutcome, boot::BootError>& outcome)
    {
        ASSERT_TRUE(outcome.has_value());
        EXPECT_EQ(*outcome, boot::StartOutcome::MinimalMode);
        EXPECT_EQ(recovery_.safeReturn.get(),
                  boot::SafeReturnStatus::MinimalMode);
        EXPECT_EQ(log_.countOf("control.restart"), 0U);
    }

    /// Ticks far past the stability window: nothing is decided on the image.
    // uses-cert: stamp GOLD 737B-D737-7328-78B1
    static void expectNothingDecided(boot::Application& app,
                                     const fakes::CallLog& log)
    {
        ASSERT_TRUE(app.confirmTick(at(boot_test::kOneHourMs)).has_value());
        ASSERT_TRUE(
            app.confirmTick(at(boot_test::kOneHourMs * 2))
                        .has_value());
        EXPECT_EQ(log.countOf("control.confirm"), 0U);
        EXPECT_EQ(log.countOf("control.reject"), 0U);
        EXPECT_EQ(log.countOf("control.restart"), 0U);
    }
};

}  // namespace

/// The guard asks for safe and the activation is refused: the network starts
/// and no restart is asked.
// uses-cert: stamp GOLD 1C99-9C12-BD7B-64D3
TEST_F(MinimalModeTest, GuardWithoutSafeStaysUpAndServes)
{
    reachTheLimit();
    expectMinimal(application().startOrder());
    EXPECT_EQ(log_.countOf("http.start"), 1U);
    EXPECT_EQ(guarding_.history.abnormalCount().value(),
              boot::kMaxAbnormalResets);
}

/// A healthy board in minimal mode is never confirmed.
// uses-cert: stamp GOLD 1265-2960-BD48-A58D
TEST_F(MinimalModeTest, HealthyBoardIsNeverConfirmed)
{
    reachTheLimit();
    auto app = application();
    static_cast<void>(app.startOrder());
    expectNothingDecided(app, log_);
}

/// The stable uptime does not clear a count held at the limit.
// uses-cert: stamp GOLD 0BBB-71A6-5CB9-3B79
TEST_F(MinimalModeTest, HeldCountOutlivesTheStableUptime)
{
    reachTheLimit();
    auto app = application();
    static_cast<void>(app.startOrder());
    expectNothingDecided(app, log_);
    EXPECT_EQ(guarding_.history.abnormalCount().value(),
              boot::kMaxAbnormalResets);
}

/// A fault in minimal mode does not reject the image, which would restart.
// uses-cert: stamp GOLD CCCF-266D-0E61-E57B
TEST_F(MinimalModeTest, FaultyBoardIsNeverRejected)
{
    reachTheLimit();
    auto app = application();
    static_cast<void>(app.startOrder());
    boot::HealthReport stuck = healthAt(boot_test::kOneHourMs);
    stuck.snapshot.taskStuck = true;
    health_.setReport(stuck);
    expectNothingDecided(app, log_);
}

/// Without credentials and BLE, the safe image is not asked for again.
// uses-cert: stamp GOLD 63F7-53C6-15AE-11B0
TEST_F(MinimalModeTest, MissingCredentialsAskForNothing)
{
    reachTheLimit();
    network_.credentials.setMissing();
    auto app = application();
    static_cast<void>(app.startOrder());
    expectNothingDecided(app, log_);
    EXPECT_EQ(log_.countOf("control.selectSlot.1"), 1U);
}

/// A network that cannot start does not end the minimal mode in an error.
// uses-cert: stamp GOLD 80D0-0AD9-9BC7-13DC
TEST_F(MinimalModeTest, FailingNetworkStillEndsInMinimalMode)
{
    reachTheLimit();
    network_.stack.failStart();
    expectMinimal(application().startOrder());
}

/// A counter that cannot be read, with no safe image to go to.
// uses-cert: stamp GOLD 1B26-3A32-D612-A778
TEST_F(MinimalModeTest, UnreadableCounterEndsInMinimalMode)
{
    guarding_.history.failReads();
    expectMinimal(application().startOrder());
}

/// After the limit, a power cycle, a RESET press or a fault finds the safe
/// image still missing: minimal again, with no restart.
// uses-cert: stamp GOLD DEB1-9A62-702A-CA90
TEST_F(MinimalModeTest, LaterBootsStayMinimal)
{
    reachTheLimit();
    static_cast<void>(application().startOrder());
    for (const auto kind :
         {boot::ResetKind::PowerOn, boot::ResetKind::External,
          boot::ResetKind::Panic, boot::ResetKind::Watchdog,
          boot::ResetKind::PowerOn}) {
        guarding_.history.setLastReset(kind);
        expectMinimal(application().startOrder());
    }
}

/// A restart asked by a command does not free the image that was held: only
/// an update, which is another image, gets a new trial.
// uses-cert: stamp GOLD B17D-B028-B9F0-0270
TEST_F(MinimalModeTest, CommandedRestartStaysMinimal)
{
    reachTheLimit();
    static_cast<void>(application().startOrder());
    guarding_.history.setLastReset(boot::ResetKind::Software);
    expectMinimal(application().startOrder());
    EXPECT_EQ(guarding_.history.abnormalCount().value(),
              boot::kMaxAbnormalResets);
}

/// Server and safe image both failing below the limit: a restart is asked,
/// and the next boot finds it counted.
// uses-cert: stamp GOLD E235-19BF-272C-1521
TEST_F(MinimalModeTest, FailedBootRestartsAndIsCounted)
{
    network_.http.failStart();
    const auto outcome = application().startOrder();
    ASSERT_FALSE(outcome.has_value());
    EXPECT_EQ(log_.countOf("control.restart"), 1U);
    EXPECT_EQ(guarding_.history.abnormalCount().value(), 1);
}

/// Boot after boot, the restarts stop before the limit: never a loop.
// uses-cert: stamp GOLD 85D4-1B53-AF67-7537
TEST_F(MinimalModeTest, FailedBootsEndInMinimalModeNotInALoop)
{
    network_.stack.failStart();
    static_cast<void>(application().startOrder());
    guarding_.history.setLastReset(boot::ResetKind::Software);
    for (std::size_t boot = 1; boot < boot::kMaxAbnormalResets * 2; ++boot) {
        static_cast<void>(application().startOrder());
    }
    EXPECT_EQ(log_.countOf("control.restart"),
              static_cast<std::size_t>(boot::kMaxAbnormalResets - 1));
    EXPECT_EQ(recovery_.safeReturn.get(),
              boot::SafeReturnStatus::MinimalMode);
}

/// A failed boot that cannot be counted is not restarted.
// uses-cert: stamp GOLD 68B9-6BA0-A2E8-44D0
TEST_F(MinimalModeTest, UncountableFailedBootIsNotRestarted)
{
    guarding_.history.failWrites();
    network_.http.failStart();
    expectMinimal(application().startOrder());
}
