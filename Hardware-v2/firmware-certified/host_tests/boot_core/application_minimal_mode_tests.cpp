// uses-cert: stamp-file GOLD 285B-6DBF-D088-D588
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
// uses-cert: stamp GOLD 5641-AA4A-0A9B-EDB4
class MinimalModeTest : public ApplicationTest {
protected:
    // uses-cert: stamp GOLD D00E-ED61-2902-E62D
    MinimalModeTest() { recovery_.control.failSelect(); }

    /// Makes this boot the one at which the guard asks for the safe image.
    // uses-cert: stamp GOLD 439F-CB96-AC04-FCB1
    void reachTheLimit()
    {
        history_.setLastReset(boot::ResetKind::Panic);
        history_.setAbnormalCount(boot::kMaxAbnormalResets - 1);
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
    // uses-cert: stamp GOLD 4987-0068-5654-40F0
    static void expectNothingDecided(boot::Application& app,
                                     const fakes::CallLog& log)
    {
        ASSERT_TRUE(app.confirmTick(at(boot::kStabilityWindow)).has_value());
        ASSERT_TRUE(
            app.confirmTick(at(boot::kStabilityWindow * 2))
                        .has_value());
        EXPECT_EQ(log.countOf("control.confirm"), 0U);
        EXPECT_EQ(log.countOf("control.reject"), 0U);
        EXPECT_EQ(log.countOf("control.restart"), 0U);
    }
};

}  // namespace

/// The guard asks for safe and the activation is refused: the network starts
/// and no restart is asked.
// uses-cert: stamp GOLD 843E-2128-1D47-1DC6
TEST_F(MinimalModeTest, GuardWithoutSafeStaysUpAndServes)
{
    reachTheLimit();
    expectMinimal(application().startOrder());
    EXPECT_EQ(log_.countOf("http.start"), 1U);
    EXPECT_EQ(history_.abnormalCount().value(), boot::kMaxAbnormalResets);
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

/// A fault in minimal mode does not reject the image, which would restart.
// uses-cert: stamp GOLD 84E9-572E-237C-4D3C
TEST_F(MinimalModeTest, FaultyBoardIsNeverRejected)
{
    reachTheLimit();
    auto app = application();
    static_cast<void>(app.startOrder());
    boot::HealthReport stuck = healthAt(boot::kStabilityWindow);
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
// uses-cert: stamp GOLD CCA3-47D2-6B75-DADA
TEST_F(MinimalModeTest, UnreadableCounterEndsInMinimalMode)
{
    history_.failReads();
    expectMinimal(application().startOrder());
}

/// After the limit, a power cycle, a RESET press or a fault finds the safe
/// image still missing: minimal again, with no restart.
// uses-cert: stamp GOLD 9BCC-5B6B-49FE-F874
TEST_F(MinimalModeTest, LaterBootsStayMinimal)
{
    reachTheLimit();
    static_cast<void>(application().startOrder());
    for (const auto kind :
         {boot::ResetKind::PowerOn, boot::ResetKind::External,
          boot::ResetKind::Panic, boot::ResetKind::Watchdog,
          boot::ResetKind::PowerOn}) {
        history_.setLastReset(kind);
        expectMinimal(application().startOrder());
    }
}

/// A restart asked by an update or a command gets one trial of the image,
/// whose confirmation clears the count.
// uses-cert: stamp GOLD 7E5E-8AD5-1234-FF62
TEST_F(MinimalModeTest, CommandedRestartGetsATrial)
{
    reachTheLimit();
    static_cast<void>(application().startOrder());
    history_.setLastReset(boot::ResetKind::Software);
    auto app = application();
    const auto outcome = app.startOrder();
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(*outcome, boot::StartOutcome::Continued);
    static_cast<void>(app.confirmTick(at(boot::kStabilityWindow)));
    EXPECT_EQ(log_.countOf("control.confirm"), 1U);
    EXPECT_EQ(history_.abnormalCount().value(), 0);
}

/// Server and safe image both failing below the limit: a restart is asked,
/// and the next boot finds it counted.
// uses-cert: stamp GOLD 7ACC-C7CC-6F93-7F4F
TEST_F(MinimalModeTest, FailedBootRestartsAndIsCounted)
{
    network_.http.failStart();
    const auto outcome = application().startOrder();
    ASSERT_FALSE(outcome.has_value());
    EXPECT_EQ(log_.countOf("control.restart"), 1U);
    EXPECT_EQ(history_.abnormalCount().value(), 1);
}

/// Boot after boot, the restarts stop before the limit: never a loop.
// uses-cert: stamp GOLD C238-F436-09A4-B026
TEST_F(MinimalModeTest, FailedBootsEndInMinimalModeNotInALoop)
{
    network_.stack.failStart();
    static_cast<void>(application().startOrder());
    history_.setLastReset(boot::ResetKind::Software);
    for (std::size_t boot = 1; boot < boot::kMaxAbnormalResets * 2; ++boot) {
        static_cast<void>(application().startOrder());
    }
    EXPECT_EQ(log_.countOf("control.restart"),
              static_cast<std::size_t>(boot::kMaxAbnormalResets - 1));
    EXPECT_EQ(recovery_.safeReturn.get(),
              boot::SafeReturnStatus::MinimalMode);
}

/// A failed boot that cannot be counted is not restarted.
// uses-cert: stamp GOLD 0471-DC20-A263-2838
TEST_F(MinimalModeTest, UncountableFailedBootIsNotRestarted)
{
    history_.failWrites();
    network_.http.failStart();
    expectMinimal(application().startOrder());
}
