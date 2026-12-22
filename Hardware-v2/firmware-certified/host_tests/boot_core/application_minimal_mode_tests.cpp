// uses-cert: stamp-file GOLD D53C-8200-31D1-FEC4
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
// uses-cert: stamp GOLD 32C2-ADEC-6745-9BAC
class MinimalModeTest : public ApplicationTest {
protected:
    // uses-cert: stamp GOLD D00E-ED61-2902-E62D
    MinimalModeTest() { recovery_.control.failSelect(); }

    /// Makes this boot the one at which the guard asks for the safe image.
    // uses-cert: stamp GOLD 0DD3-57CA-4584-111C
    void reachTheLimit()
    {
        guarding_.history.setLastReset(boot::ResetKind::Panic);
        guarding_.history.setAbnormalCount(boot::kMaxAbnormalResets - 1);
    }

    /// The boot ended in minimal mode: published, and no restart asked.
    // uses-cert: stamp GOLD 2A99-1E24-2B40-E92A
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
    // uses-cert: stamp GOLD 5A85-48C3-81E9-297F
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
// uses-cert: stamp GOLD 77C6-DA89-50A5-104D
TEST_F(MinimalModeTest, GuardWithoutSafeStaysUpAndServes)
{
    reachTheLimit();
    expectMinimal(application().startOrder());
    EXPECT_EQ(log_.countOf("http.start"), 1U);
    EXPECT_EQ(guarding_.history.abnormalCount().value(),
              boot::kMaxAbnormalResets);
}

/// A healthy board in minimal mode is never confirmed.
// uses-cert: stamp GOLD BF30-7B83-39F1-C9E6
TEST_F(MinimalModeTest, HealthyBoardIsNeverConfirmed)
{
    reachTheLimit();
    auto app = application();
    static_cast<void>(app.startOrder());
    expectNothingDecided(app, log_);
}

/// The stable uptime does not clear a count held at the limit.
// uses-cert: stamp GOLD D0F7-553B-A455-E354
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
// uses-cert: stamp GOLD 3D7F-780B-541B-3BBD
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
// uses-cert: stamp GOLD D684-B96F-904F-91D2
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
// uses-cert: stamp GOLD 2163-F522-3CAD-2B3A
TEST_F(MinimalModeTest, FailingNetworkStillEndsInMinimalMode)
{
    reachTheLimit();
    network_.stack.failStart();
    expectMinimal(application().startOrder());
}

/// A counter that cannot be read, with no safe image to go to.
// uses-cert: stamp GOLD B9F9-4DF4-5272-CB36
TEST_F(MinimalModeTest, UnreadableCounterEndsInMinimalMode)
{
    guarding_.history.failReads();
    expectMinimal(application().startOrder());
}

/// After the limit, a power cycle, a RESET press or a fault finds the safe
/// image still missing: minimal again, with no restart.
// uses-cert: stamp GOLD ACF8-06DB-13BE-4DFB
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
// uses-cert: stamp GOLD 5CFC-51B6-615C-3C7F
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
// uses-cert: stamp GOLD 96DC-1807-9B20-23CE
TEST_F(MinimalModeTest, FailedBootRestartsAndIsCounted)
{
    network_.http.failStart();
    const auto outcome = application().startOrder();
    ASSERT_FALSE(outcome.has_value());
    EXPECT_EQ(log_.countOf("control.restart"), 1U);
    EXPECT_EQ(guarding_.history.abnormalCount().value(), 1);
}

/// Boot after boot, the restarts stop before the limit: never a loop.
// uses-cert: stamp GOLD 9B65-7AF0-AB1C-43AB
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
// uses-cert: stamp GOLD D6A6-E873-8648-5C72
TEST_F(MinimalModeTest, UncountableFailedBootIsNotRestarted)
{
    guarding_.history.failWrites();
    network_.http.failStart();
    expectMinimal(application().startOrder());
}
